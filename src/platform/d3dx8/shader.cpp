// shader.cpp -- D3DXAssembleShader of D3DX 8 for the builds without the
// DirectX 8.1 SDK: the text of a vertex shader (vs.1.0, vs.1.1) or a pixel
// shader (ps.1.0 to ps.1.4) to the tokens that
// IDirect3DDevice8::CreateVertexShader and CreatePixelShader take, and the
// ID3DXBuffer that holds them.
//
// The tokens are Direct3D 8's (d3d8types.h): a version token, then each
// instruction (its opcode, the co-issue bit of a "+" line), its
// destination (register type and number, write mask, _sat, the shift of
// _x2 _x4 _x8 _d2 _d4 _d8) and its sources (register, swizzle, negation
// and the modifiers _bias _bx2 _x2 1-x, the address register of
// c[a0.x + n]), "def" with its four floats, and the end token.
// Comments (; and //) are skipped. Errors go to the error buffer, as text.
#include <windows.h>
#include "d3dx8.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <vector>

namespace {

// --- ID3DXBuffer -------------------------------------------------------------

class Buffer final : public ID3DXBuffer {
public:
    explicit Buffer(DWORD size) : m_Ref(1), m_Data(size) {}
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID, void **out) override { *out = nullptr; return E_NOINTERFACE; }
    ULONG STDMETHODCALLTYPE AddRef() override { return ++m_Ref; }
    ULONG STDMETHODCALLTYPE Release() override
    {
        ULONG r = --m_Ref;
        if (!r)
            delete this;
        return r;
    }
    LPVOID STDMETHODCALLTYPE GetBufferPointer() override { return m_Data.empty() ? nullptr : m_Data.data(); }
    DWORD STDMETHODCALLTYPE GetBufferSize() override { return (DWORD)m_Data.size(); }

private:
    ULONG m_Ref;
    std::vector<BYTE> m_Data;
};

// --- the tokens -------------------------------------------------------------

enum Op {
    NOP = 0, MOV, ADD, SUB, MAD, MUL, RCP, RSQ, DP3, DP4, MIN, MAX, SLT, SGE, EXP, LOG, LIT, DST, LRP, FRC,
    M4x4, M4x3, M3x4, M3x3, M3x2,
    TEXCOORD = 64, TEXKILL, TEX, TEXBEM, TEXBEML, TEXREG2AR, TEXREG2GB, TEXM3x2PAD, TEXM3x2TEX,
    TEXM3x3PAD, TEXM3x3TEX, TEXM3x3DIFF, TEXM3x3SPEC, TEXM3x3VSPEC, EXPP, LOGP, CND, DEF, TEXREG2RGB,
    TEXDP3TEX, TEXM3x2DEPTH, TEXDP3, TEXM3x3, TEXDEPTH, CMP, BEM,
    PHASE = 0xfffd,
};

// the registers' types
enum { R_TEMP = 0, R_INPUT, R_CONST, R_ADDR_TEX, R_RASTOUT, R_ATTROUT, R_TEXCRDOUT };

const DWORD PARAM = 0x80000000u;
const DWORD COISSUE = 0x40000000u;
const DWORD SAT = 1u << 20;
const DWORD RELATIVE = 1u << 13;

struct OpInfo {
    const char *name;
    Op op;
    int nsrc;           // sources after the destination; -1: def
    bool dest;
};

const OpInfo kOps[] = {
    { "nop", NOP, 0, false }, { "mov", MOV, 1, true }, { "add", ADD, 2, true }, { "sub", SUB, 2, true },
    { "mad", MAD, 3, true }, { "mul", MUL, 2, true }, { "rcp", RCP, 1, true }, { "rsq", RSQ, 1, true },
    { "dp3", DP3, 2, true }, { "dp4", DP4, 2, true }, { "min", MIN, 2, true }, { "max", MAX, 2, true },
    { "slt", SLT, 2, true }, { "sge", SGE, 2, true }, { "exp", EXP, 1, true }, { "log", LOG, 1, true },
    { "lit", LIT, 1, true }, { "dst", DST, 2, true }, { "lrp", LRP, 3, true }, { "frc", FRC, 1, true },
    { "m4x4", M4x4, 2, true }, { "m4x3", M4x3, 2, true }, { "m3x4", M3x4, 2, true },
    { "m3x3", M3x3, 2, true }, { "m3x2", M3x2, 2, true },
    { "texcoord", TEXCOORD, 0, true }, { "texcrd", TEXCOORD, 1, true }, { "texkill", TEXKILL, 0, true },
    { "tex", TEX, 0, true }, { "texld", TEX, 1, true }, { "texbem", TEXBEM, 1, true },
    { "texbeml", TEXBEML, 1, true }, { "texreg2ar", TEXREG2AR, 1, true },
    { "texreg2gb", TEXREG2GB, 1, true }, { "texm3x2pad", TEXM3x2PAD, 1, true },
    { "texm3x2tex", TEXM3x2TEX, 1, true }, { "texm3x3pad", TEXM3x3PAD, 1, true },
    { "texm3x3tex", TEXM3x3TEX, 1, true }, { "texm3x3diff", TEXM3x3DIFF, 1, true },
    { "texm3x3spec", TEXM3x3SPEC, 2, true }, { "texm3x3vspec", TEXM3x3VSPEC, 1, true },
    { "expp", EXPP, 1, true }, { "logp", LOGP, 1, true }, { "cnd", CND, 3, true },
    { "def", DEF, -1, true }, { "texreg2rgb", TEXREG2RGB, 1, true }, { "texdp3tex", TEXDP3TEX, 1, true },
    { "texm3x2depth", TEXM3x2DEPTH, 1, true }, { "texdp3", TEXDP3, 1, true },
    { "texm3x3", TEXM3x3, 1, true }, { "texdepth", TEXDEPTH, 0, true }, { "cmp", CMP, 3, true },
    { "bem", BEM, 2, true }, { "phase", PHASE, 0, false },
};

struct Assembler {
    bool pixel = false;
    int major = 0, minor = 0;
    std::vector<DWORD> tokens;
    std::string errors;
    int line = 0;
    bool failed = false;

    void error(const char *fmt, const char *what)
    {
        char buf[256];
        snprintf(buf, sizeof(buf), "(%d): error: ", line);
        errors += buf;
        snprintf(buf, sizeof(buf), fmt, what);
        errors += buf;
        errors += "\n";
        failed = true;
    }

    // a register's name to its type and number; false if it is none
    bool reg(const char *s, size_t n, int *type, int *num, bool *relative)
    {
        std::string r(s, n);
        for (auto &c : r)
            c = (char)tolower((unsigned char)c);
        *relative = false;
        auto number = [](const std::string &t, size_t from, int *out) {
            if (from >= t.size() || !isdigit((unsigned char)t[from]))
                return false;
            *out = atoi(t.c_str() + from);
            return true;
        };
        if (r == "opos") { *type = R_RASTOUT; *num = 0; return true; }
        if (r == "ofog") { *type = R_RASTOUT; *num = 1; return true; }
        if (r == "opts") { *type = R_RASTOUT; *num = 2; return true; }
        if (r.compare(0, 2, "od") == 0) { *type = R_ATTROUT; return number(r, 2, num); }
        if (r.compare(0, 2, "ot") == 0) { *type = R_TEXCRDOUT; return number(r, 2, num); }
        if (r == "a0") { *type = R_ADDR_TEX; *num = 0; return true; }
        if (r[0] == 'c' && r.size() > 1 && r[1] == '[') {
            // c[n], c[a0.x + n], c[n + a0.x]
            std::string in;
            for (char c : r.substr(2))
                if (c != ' ' && c != '\t' && c != ']')
                    in += c;
            *type = R_CONST;
            *num = 0;
            size_t a = in.find("a0.x");
            if (a != std::string::npos) {
                *relative = true;
                in.erase(a, 4);
                for (auto &c : in)
                    if (c == '+')
                        c = ' ';
            }
            *num = atoi(in.c_str());
            return true;
        }
        switch (r[0]) {
        case 'r': *type = R_TEMP; return number(r, 1, num);
        case 'v': *type = R_INPUT; return number(r, 1, num);
        case 'c': *type = R_CONST; return number(r, 1, num);
        case 't': *type = R_ADDR_TEX; return number(r, 1, num);     // ps: a texture register
        default: return false;
        }
    }

    DWORD reg_bits(int type, int num) const
    {
        return PARAM | ((DWORD)type << 28) | ((DWORD)num & 0x7ff);
    }

    // a component's index: x y z w, or r g b a
    static int comp(char c)
    {
        switch (tolower((unsigned char)c)) {
        case 'x': case 'r': return 0;
        case 'y': case 'g': return 1;
        case 'z': case 'b': return 2;
        case 'w': case 'a': return 3;
        default: return -1;
        }
    }

    // "r0.xyz" and its modifiers to a destination token
    bool dest(std::string s, DWORD mods, DWORD *out)
    {
        size_t dot = s.find('.');
        std::string name = s.substr(0, dot);
        int type, num;
        bool rel;
        if (!reg(name.data(), name.size(), &type, &num, &rel)) {
            error("bad destination register '%s'", s.c_str());
            return false;
        }
        DWORD mask = 0xf0000;
        if (dot != std::string::npos) {
            mask = 0;
            for (size_t i = dot + 1; i < s.size(); i++) {
                int c = comp(s[i]);
                if (c < 0) {
                    error("bad write mask '%s'", s.c_str());
                    return false;
                }
                mask |= 0x10000u << c;
            }
        }
        *out = reg_bits(type, num) | mask | mods;
        return true;
    }

    // "-t0_bx2.a", "1-r0", "c[a0.x + 4].xyzw" to a source token
    bool source(std::string s, DWORD *out)
    {
        bool neg = false, comp1 = false;
        if (s.compare(0, 2, "1-") == 0) {
            comp1 = true;
            s = s.substr(2);
        }
        if (!s.empty() && s[0] == '-') {
            neg = true;
            s = s.substr(1);
        }
        // the register: up to a dot or an underscore (c[...] has dots inside)
        size_t end;
        if (s.size() > 1 && s[1] == '[') {
            end = s.find(']');
            if (end == std::string::npos) {
                error("missing ] in '%s'", s.c_str());
                return false;
            }
            end++;
        } else {
            end = s.find_first_of("._");
            if (end == std::string::npos)
                end = s.size();
        }
        int type, num;
        bool rel;
        if (!reg(s.data(), end, &type, &num, &rel)) {
            error("bad source register '%s'", s.c_str());
            return false;
        }
        std::string rest = s.substr(end);
        DWORD mod = 0;      // D3DSPSM_NONE
        // the modifier (_bias _bx2 _x2 ...), before or after the swizzle
        size_t us = rest.find('_');
        std::string m, swz;
        if (us != std::string::npos) {
            size_t dot = rest.find('.', us);
            m = rest.substr(us + 1, dot == std::string::npos ? std::string::npos : dot - us - 1);
            swz = rest.substr(0, us) + (dot == std::string::npos ? "" : rest.substr(dot));
        } else {
            swz = rest;
        }
        for (auto &c : m)
            c = (char)tolower((unsigned char)c);
        if (m.empty())
            mod = neg ? 1 : 0;                      // NEG
        else if (m == "bias")
            mod = neg ? 3 : 2;                      // BIASNEG, BIAS
        else if (m == "bx2")
            mod = neg ? 5 : 4;                      // SIGNNEG, SIGN
        else if (m == "x2")
            mod = neg ? 8 : 7;                      // X2NEG, X2
        else if (m == "dz" || m == "db")
            mod = 9;
        else if (m == "dw" || m == "da")
            mod = 10;
        else {
            error("bad source modifier '%s'", s.c_str());
            return false;
        }
        if (comp1)
            mod = 6;                                // COMP
        DWORD swizzle = 0xe4;   // .xyzw
        if (!swz.empty()) {
            if (swz[0] != '.') {
                error("bad source '%s'", s.c_str());
                return false;
            }
            std::string c = swz.substr(1);
            if (c.empty() || c.size() > 4) {
                error("bad swizzle '%s'", s.c_str());
                return false;
            }
            int sel[4];
            for (size_t i = 0; i < 4; i++) {
                int k = comp(c[i < c.size() ? i : c.size() - 1]);    // the last one repeats
                if (k < 0) {
                    error("bad swizzle '%s'", s.c_str());
                    return false;
                }
                sel[i] = k;
            }
            swizzle = (DWORD)(sel[0] | (sel[1] << 2) | (sel[2] << 4) | (sel[3] << 6));
        }
        *out = reg_bits(type, num) | (swizzle << 16) | (mod << 24) | (rel ? RELATIVE : 0);
        return true;
    }

    static std::vector<std::string> split_operands(const std::string &s)
    {
        std::vector<std::string> out;
        std::string cur;
        int depth = 0;
        for (char c : s) {
            if (c == '[') depth++;
            if (c == ']') depth--;
            if (c == ',' && depth == 0) {
                out.push_back(cur);
                cur.clear();
                continue;
            }
            if ((c == ' ' || c == '\t') && depth == 0)
                continue;
            cur += c;
        }
        if (!cur.empty() || !out.empty())
            out.push_back(cur);
        return out;
    }

    void statement(std::string s)
    {
        // the co-issue of a pixel shader
        bool coissue = false;
        size_t i = s.find_first_not_of(" \t");
        if (i == std::string::npos)
            return;
        s = s.substr(i);
        if (s[0] == '+') {
            coissue = true;
            s = s.substr(1);
            s = s.substr(s.find_first_not_of(" \t") == std::string::npos ? s.size() : s.find_first_not_of(" \t"));
        }
        size_t sp = s.find_first_of(" \t");
        std::string word = s.substr(0, sp), args = sp == std::string::npos ? "" : s.substr(sp);
        for (auto &c : word)
            c = (char)tolower((unsigned char)c);
        // the version
        if (word.compare(0, 3, "vs.") == 0 || word.compare(0, 3, "ps.") == 0) {
            if (!tokens.empty()) {
                error("the version '%s' is not first", word.c_str());
                return;
            }
            pixel = word[0] == 'p';
            major = atoi(word.c_str() + 3);
            minor = word.size() > 5 ? atoi(word.c_str() + 5) : 0;
            if (major != 1 || minor > (pixel ? 4 : 1)) {
                error("version '%s' not supported", word.c_str());
                return;
            }
            tokens.push_back((pixel ? 0xffff0000u : 0xfffe0000u) | ((DWORD)major << 8) | (DWORD)minor);
            return;
        }
        if (tokens.empty()) {
            error("the shader has no version before '%s'", word.c_str());
            return;
        }
        // the opcode and its modifiers: mul_x2_sat, dp3_sat, ...
        DWORD dmods = 0;
        size_t us = word.find('_');
        std::string base = word.substr(0, us);
        while (us != std::string::npos) {
            size_t next = word.find('_', us + 1);
            std::string m = word.substr(us + 1, next == std::string::npos ? std::string::npos : next - us - 1);
            if (m == "sat") dmods |= SAT;
            else if (m == "x2") dmods |= 1u << 24;
            else if (m == "x4") dmods |= 2u << 24;
            else if (m == "x8") dmods |= 3u << 24;
            else if (m == "d2") dmods |= 0xfu << 24;
            else if (m == "d4") dmods |= 0xeu << 24;
            else if (m == "d8") dmods |= 0xdu << 24;
            else {
                error("bad instruction modifier in '%s'", word.c_str());
                return;
            }
            us = next;
        }
        const OpInfo *op = nullptr;
        for (const auto &o : kOps)
            if (base == o.name) {
                op = &o;
                break;
            }
        if (!op) {
            error("unknown instruction '%s'", word.c_str());
            return;
        }
        std::vector<std::string> a = split_operands(args);
        if (op->op == DEF) {
            if (a.size() != 5) {
                error("def needs a register and 4 values: '%s'", s.c_str());
                return;
            }
            DWORD d;
            if (!dest(a[0], 0, &d))
                return;
            tokens.push_back(DEF);
            tokens.push_back(d);
            for (int k = 1; k < 5; k++) {
                float f = strtof(a[k].c_str(), nullptr);
                DWORD v;
                memcpy(&v, &f, 4);
                tokens.push_back(v);
            }
            return;
        }
        size_t want = (op->dest ? 1 : 0) + (size_t)op->nsrc;
        // tex of ps.1.4 has a source; of ps.1.0-1.3 none (texld is ps.1.4's)
        if ((op->op == TEX || op->op == TEXCOORD) && a.size() == 2)
            want = 2;
        if (a.size() != want) {
            error("wrong number of operands: '%s'", s.c_str());
            return;
        }
        DWORD inst = (DWORD)op->op | (coissue ? COISSUE : 0);
        std::vector<DWORD> params;
        if (op->dest) {
            DWORD d;
            if (!dest(a[0], dmods, &d))
                return;
            params.push_back(d);
        }
        for (size_t k = op->dest ? 1 : 0; k < a.size(); k++) {
            DWORD t;
            if (!source(a[k], &t))
                return;
            params.push_back(t);
        }
        tokens.push_back(inst);
        tokens.insert(tokens.end(), params.begin(), params.end());
    }

    void run(const char *src, size_t len)
    {
        std::string text(src, len);
        size_t pos = 0;
        while (pos <= text.size()) {
            size_t nl = text.find('\n', pos);
            std::string l = text.substr(pos, nl == std::string::npos ? std::string::npos : nl - pos);
            line++;
            // comments
            size_t c = l.find(';');
            size_t c2 = l.find("//");
            if (c2 != std::string::npos && (c == std::string::npos || c2 < c))
                c = c2;
            if (c != std::string::npos)
                l.erase(c);
            for (auto &ch : l)
                if (ch == '\r')
                    ch = ' ';
            statement(l);
            if (nl == std::string::npos)
                break;
            pos = nl + 1;
        }
        if (!failed && tokens.empty())
            error("%s", "no shader");
        tokens.push_back(0x0000ffff);
    }
};

HRESULT make_buffer(const void *data, size_t size, LPD3DXBUFFER *out)
{
    if (!out)
        return D3D_OK;
    Buffer *b = new Buffer((DWORD)size);
    if (size)
        memcpy(b->GetBufferPointer(), data, size);
    *out = b;
    return D3D_OK;
}

} // namespace

extern "C" {

HRESULT D3DXCreateBuffer(DWORD size, LPD3DXBUFFER *out)
{
    if (!out)
        return D3DERR_INVALIDCALL;
    *out = new Buffer(size);
    return D3D_OK;
}

HRESULT D3DXAssembleShader(LPCVOID src, UINT len, DWORD flags, LPD3DXBUFFER *constants,
                           LPD3DXBUFFER *code, LPD3DXBUFFER *errors)
{
    Assembler a;
    (void)flags;
    if (constants)
        *constants = nullptr;
    if (code)
        *code = nullptr;
    if (errors)
        *errors = nullptr;
    if (!src)
        return D3DERR_INVALIDCALL;
    a.run((const char *)src, len);
    if (a.failed) {
        if (errors)
            make_buffer(a.errors.c_str(), a.errors.size() + 1, errors);
        return D3DXERR_INVALIDDATA;
    }
    return make_buffer(a.tokens.data(), a.tokens.size() * sizeof(DWORD), code);
}

} // extern "C"
