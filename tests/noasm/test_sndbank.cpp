// noasm-file: src/dfbhd/sndbank.c
// noasm-names: RunScript g_Ops GGRnd FSet FClear FIsSet FIsClear
//
// tests/noasm/test_sndbank.cpp -- the machine of the music's scripts: the
// C interpreter (RunScript, its opcodes and natives) against the assembly,
// on random programs. Each program keeps the depth of the stack right
// (forward jumps over balanced blocks; switches in and out of range, with
// empty cases and a case that jumps; the natives; blocks; arguments; a
// call; an event that returns), and ends with End, Goto or Restart. Both
// machines start from the same memory; after each run the stack, the data
// block, the VM and the globals must be the same.
#include <windows.h>
extern "C" {
#include "nlib.h"
#include "sound.h"
}
#include "noasm_test.h"
#include <vector>
#include <stdlib.h>

extern "C" {
void RunScript(VM *vm);
void noasm_RunScript(VM *vm);
int GGRnd(int *sp);
int noasm_GGRnd(int *sp);
int FSet(int *sp);
int noasm_FSet(int *sp);
int FClear(int *sp);
int noasm_FClear(int *sp);
int FIsSet(int *sp);
int noasm_FIsSet(int *sp);
int FIsClear(int *sp);
int noasm_FIsClear(int *sp);
void GEcho(int *sp);
void GSV(int *sp);
void GSDV(int *sp);
void GFB(int *sp);
extern int g_VmStack[1024];
extern unsigned char *g_VmCalls[1024];
extern int g_VmLocalsChanged, g_VmSteps, g_Fade, g_FadeTarget, g_SongLeft;
extern unsigned int g_RandSeed;
extern int (*g_ScriptFuncs[32])(void);
extern unsigned char *g_VmPc;
}

enum {
    NOP = 0, PUSHB = 1, PUSHI = 2, PUSHL = 3, PUSHG = 4, PUSHLA = 5, PUSHGA = 6, PUSHT = 7,
    POPL = 8, POPG = 9, POPLB = 10, POPGB = 11, PUSHVM = 12, CLEAR = 15,
    ADD = 16, SUB, MUL, DIV, MOD, LAND, LOR, AND, OR, XOR, NEG, NOT, SHL, SHR, LNOT,
    EQ = 32, NE, GE, LE, GT, LT,
    INCL = 40, DECL, INCG, DECG,
    JUMP = 48, JF, JT, CALLF, CALL, SWITCH, POPARGS = 56, RET, END, GOTO,
    RESTART = 63, OPNATIVE = 64
};

enum { LOCALS = 64, GLOBALS = 64, ARGS = 16 };     // bytes; the arguments go to globals + 16

static std::vector<unsigned char> g_Code;
static int g_Depth;

static void b(int v) { g_Code.push_back((unsigned char)v); }
static void i4(int v) { for (int k = 0; k < 4; k++) b(v >> (8 * k)); }
static void push_any(void)
{
    switch (rnd() % 7) {
    case 0: b(PUSHB); b(rnd()); break;
    case 1: b(PUSHI); i4(rnd() % 3 ? (int)rnd() : rnd_in(-3, 3)); break;
    case 2: b(PUSHL); b(rnd_in(0, LOCALS / 4 - 1) * 4); break;
    case 3: b(PUSHG); b(rnd_in(0, GLOBALS / 4 - 1) * 4); break;
    case 4: b(PUSHT); b(rnd_in(0, 7)); break;
    case 5: b(PUSHB); b(rnd_in(0, 40)); break;
    default: b(PUSHI); i4((int)0x80000000 + rnd_in(0, 2)); break;
    }
    g_Depth++;
}
static int g_FwdCount;
static int g_CallTarget;
// a jump over a balanced block to the end of it (patched)
static void fwd_jump(int op)
{
    if (op != JUMP) {
        if (g_Depth < 1) push_any();
        g_Depth--;
    }
    b(op);
    size_t at = g_Code.size();
    i4(0);
    // the block: push and pop
    push_any();
    b(rnd() & 1 ? POPL : POPG); b(rnd_in(0, 15) * 4); g_Depth--;
    int target = (int)g_Code.size();
    for (int k = 0; k < 4; k++) g_Code[at + k] = (unsigned char)(target >> (8 * k));
    g_FwdCount++;
}

static void gen_switch(void)
{
    push_any();
    // (in range or not: the value is the next push, or the top)
    if (rnd() & 1) { b(PUSHB); b(rnd_in(0, 7)); g_Depth++; }
    g_Depth--;
    int count = rnd_in(0, 5), size = rnd() % 3 ? 2 : 5;
    b(SWITCH);
    b(count); b(0); b(size); b(5 + count * size);
    size_t start = g_Code.size();
    for (int c = 0; c < count; c++) {
        int kind = rnd() % 5;
        if (size == 2) {
            if (kind == 0) { b(0); b(0); }                          // no case
            else if (kind == 1) { b(GOTO); b(rnd_in(0, 1)); }       // ends the step at an entry
            else { b(INCL + rnd() % 4); b(rnd_in(0, 15) * 4); }     // byte changes
        } else {
            if (kind == 0) { b(0); i4(0); }
            else if (kind == 1) {                                   // a jump past the switch
                b(JUMP);
                i4((int)(start + count * size));
            } else if (kind == 2) {                                 // a jump back: the step ends
                b(JUMP);
                i4(0);
            } else { b(PUSHI); i4((int)rnd()); }                    // (5 bytes, pushes: unbalanced)
        }
    }
    // (a case that pushes changes the depth on one path only: balance it
    // by clearing the stack after the switch)
    b(CLEAR); g_Depth = 0;
}

// a random program: its code (offset 0 is code[0]) and the offset of the event code
static void gen_program(int *eventOff, int *callOff)
{
    g_Code.clear();
    g_Depth = 0;
    int n = rnd_in(5, 60);
    for (int k = 0; k < n; k++) {
        int r = rnd() % 32;
        if (r < 6) push_any();
        else if (r < 10 && g_Depth >= 2) {
            static const int ops[] = { ADD, SUB, MUL, LAND, LOR, AND, OR, XOR, SHL, SHR, EQ, NE, GE, LE, GT, LT };
            b(ops[rnd() % 16]); g_Depth--;
        } else if (r < 11) {                    // a division by a byte that is not 0
            if (g_Depth < 1) push_any();
            b(PUSHB); b(rnd_in(1, 255)); b(rnd() & 1 ? DIV : MOD);
        } else if (r < 13 && g_Depth >= 1) { static const int un[] = { NEG, NOT, LNOT }; b(un[rnd() % 3]); }
        else if (r < 15 && g_Depth >= 1) { b(rnd() & 1 ? POPL : POPG); b(rnd_in(0, 15) * 4); g_Depth--; }
        else if (r < 16) { b(INCL + rnd() % 4); b(rnd_in(0, 63)); }
        else if (r < 18) fwd_jump(JUMP + rnd() % 3);
        else if (r < 19) gen_switch();
        else if (r < 21) {                      // a native
            int f = rnd_in(0, 8);
            if (f >= 5) {                       // flags: the mask, then the address
                b(PUSHI); i4((int)rnd() >> (rnd() % 32));
                b(rnd() & 1 ? PUSHLA : PUSHGA); b(rnd_in(0, 15) * 4); b(0);
                g_Depth += 2;
            } else {
                push_any(); push_any();
            }
            b(OPNATIVE); b(f); g_Depth++;
        } else if (r < 22) {                    // a block from an address
            b(rnd() & 1 ? PUSHLA : PUSHGA); b(rnd_in(0, 7) * 4); b(0);
            b(rnd() & 1 ? POPLB : POPGB); b(rnd_in(1, 7) * 4); b(rnd_in(0, 8) * 4);
        } else if (r < 23) {                    // the arguments (also 0 of them)
            int a = rnd_in(0, 3);
            while (g_Depth < a) push_any();
            b(POPARGS); b(a); g_Depth -= a;
        } else if (r < 24) { b(CALLF); b(rnd_in(0, 3)); g_Depth++; }
        else if (r < 25) { b(PUSHVM); g_Depth++; b(CLEAR); g_Depth = 0; }
        else if (r < 26) { b(CLEAR); g_Depth = 0; }
        else b(NOP);
    }
    // a call to the end (its target: an offset from the program)
    *callOff = -1;
    if (rnd() % 4 == 0) {
        b(CALL);
        *callOff = (int)g_Code.size();
        i4(0);                                  // patched by the caller
    }
    int e = rnd() % 3;
    if (e == 0) b(END);
    else if (e == 1) { b(GOTO); b(rnd_in(0, 1)); }
    else b(RESTART);
    // the event: pushes, then returns to the pc
    *eventOff = (int)g_Code.size();
    b(PUSHB); b(7); b(POPG); b(4); b(RET);
    // the target of the call: a push and the end (a return there would read
    // below the call stack: op_Call does not move it)
    g_CallTarget = (int)g_Code.size();
    b(PUSHB); b(9); b(END);
}

static int func0(void) { return 1234; }
static int func1(void) { return -5; }

struct State {
    int stack[1024];
    unsigned char data[LOCALS + GLOBALS];
    VM vm;
    int changed, steps, fade, target, left;
    unsigned int seed;
};

static void save(State *s, VM *vm, unsigned char *data)
{
    memcpy(s->stack, g_VmStack, sizeof(s->stack));
    memcpy(s->data, data, sizeof(s->data));
    s->vm = *vm;
    s->changed = g_VmLocalsChanged; s->steps = g_VmSteps; s->fade = g_Fade;
    s->target = g_FadeTarget; s->left = g_SongLeft; s->seed = g_RandSeed;
}

int main(void)
{
    static unsigned char blob[sizeof(PROGRAM) + 4096];
    static unsigned char data[LOCALS + GLOBALS], data0[LOCALS + GLOBALS];
    static int table[8], stack0[1024];
    static unsigned char *entries[2];
    NATIVEFUNC natA[9] = { (NATIVEFUNC)GEcho, GGRnd, (NATIVEFUNC)GSV, (NATIVEFUNC)GSDV, (NATIVEFUNC)GFB,
                           FSet, FClear, FIsSet, FIsClear };
    NATIVEFUNC natC[9] = { (NATIVEFUNC)GEcho, noasm_GGRnd, (NATIVEFUNC)GSV, (NATIVEFUNC)GSDV, (NATIVEFUNC)GFB,
                           noasm_FSet, noasm_FClear, noasm_FIsSet, noasm_FIsClear };
    g_ScriptFuncs[0] = func0;
    g_ScriptFuncs[1] = func1;
    int programs = 0, events = 0;
    for (g_Input = 0; g_Input < 60000; g_Input++) {
        int eventOff, callOff;
        gen_program(&eventOff, &callOff);
        PROGRAM *prog = (PROGRAM *)blob;
        unsigned char *code = blob + sizeof(PROGRAM);
        memset(blob, 0, sizeof(blob));
        memcpy(code, g_Code.data(), g_Code.size());
        if (callOff >= 0) {     // (the call's target: an offset from the program's start)
            int t = (int)(sizeof(PROGRAM) + g_CallTarget);
            memcpy(code + callOff, &t, 4);
        }
        for (int k = 0; k < 8; k++) table[k] = (int)rnd();
        entries[0] = code;
        entries[1] = code + rnd_in(0, (int)g_Code.size() - 1) * 0;   // (both: the start)
        prog->code = code;
        prog->entries = entries;
        prog->numEntries = 2;
        prog->start = rnd_in(0, 1);
        prog->table = table;
        prog->tableSize = 8;
        prog->unknown3c = ARGS;
        prog->event = (rnd() & 1) ? code + eventOff : 0;
        for (unsigned k = 0; k < sizeof(data0); k++) data0[k] = (unsigned char)rnd();
        for (int k = 0; k < 1024; k++) stack0[k] = (int)rnd();
        unsigned int seed = rnd();
        int ev = (prog->event && rnd() % 3 == 0) ? rnd_in(1, 255) : 0;
        events += ev != 0;

        State a, c;
        VM vm;
        for (int pass = 0; pass < 2; pass++) {
            memcpy(data, data0, sizeof(data));
            memcpy(g_VmStack, stack0, sizeof(stack0));
            memset(&vm, 0, sizeof(vm));
            vm.prog = prog;
            vm.data = (char *)data;
            vm.locals = (int *)data;
            vm.globals = (char *)data + LOCALS;
            vm.natives = pass ? natC : natA;
            vm.pc = code;
            vm.event = (unsigned char)ev;
            g_VmLocalsChanged = 0; g_VmSteps = 0; g_Fade = 0; g_FadeTarget = 0; g_SongLeft = 0;
            g_RandSeed = seed;
            if (pass == 0) { RunScript(&vm); save(&a, &vm, data); }
            else { noasm_RunScript(&vm); save(&c, &vm, data); }
        }
        a.vm.natives = c.vm.natives = 0;
        bool same = !memcmp(a.stack, c.stack, sizeof(a.stack)) && !memcmp(a.data, c.data, sizeof(a.data))
                    && !memcmp(&a.vm, &c.vm, sizeof(a.vm)) && a.changed == c.changed && a.steps == c.steps
                    && a.fade == c.fade && a.target == c.target && a.left == c.left && a.seed == c.seed;
        CHECK(same);
        if (!same && g_Fail < 3) {
            printf("  program %d (%d bytes): pc %+ld / %+ld, steps %d / %d, stack %s, data %s, seed %s\n",
                   g_Input, (int)g_Code.size(), (long)(a.vm.pc - code), (long)(c.vm.pc - code), a.steps, c.steps,
                   memcmp(a.stack, c.stack, sizeof(a.stack)) ? "differs" : "same",
                   memcmp(a.data, c.data, sizeof(a.data)) ? "differs" : "same", a.seed == c.seed ? "same" : "differs");
            for (unsigned k = 0; k < sizeof(a.data); k++)
                if (a.data[k] != c.data[k]) {
                    printf("  data[%u]: %02x / %02x (was %02x)\n", k, a.data[k], c.data[k], data0[k]);
                    break;
                }
            if (getenv("DUMP")) {
                for (size_t k = 0; k < g_Code.size(); k++)
                    printf("%02x%s", g_Code[k], k % 32 == 31 ? "\n" : " ");
                printf("\n");
            }
        }
        programs++;
    }
    printf("(%d programs, %d with an event, %d jumps over blocks)\n", programs, events, g_FwdCount);
    return done();
}
