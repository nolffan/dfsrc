/* d3dx8math.h -- the math of D3DX 8 that the game uses, for the builds
 * without the DirectX 8.1 SDK (Linux, later Android): the types with their
 * C++ constructors and operators, and the functions, which
 * src/platform/d3dx8/math.c implements. The layouts and the semantics are
 * those of the SDK (row vectors, left-handed, matrices row-major as
 * D3DMATRIX). docs/PORTING.md. */
#ifndef DFSRC_D3DX8MATH_H
#define DFSRC_D3DX8MATH_H

#include <d3d8.h>
#include <math.h>

#define D3DX_PI    ((FLOAT)3.141592654f)
#define D3DX_1BYPI ((FLOAT)0.318309886f)
#define D3DXToRadian(degree) ((degree) * (D3DX_PI / 180.0f))
#define D3DXToDegree(radian) ((radian) * (180.0f / D3DX_PI))

#ifdef __cplusplus
struct D3DXVECTOR2 {
    FLOAT x, y;
    D3DXVECTOR2() {}
    D3DXVECTOR2(FLOAT fx, FLOAT fy) : x(fx), y(fy) {}
    operator FLOAT *() { return &x; }
    operator const FLOAT *() const { return &x; }
    D3DXVECTOR2 &operator+=(const D3DXVECTOR2 &v) { x += v.x; y += v.y; return *this; }
    D3DXVECTOR2 &operator-=(const D3DXVECTOR2 &v) { x -= v.x; y -= v.y; return *this; }
    D3DXVECTOR2 &operator*=(FLOAT f) { x *= f; y *= f; return *this; }
    D3DXVECTOR2 &operator/=(FLOAT f) { FLOAT i = 1.0f / f; x *= i; y *= i; return *this; }
    D3DXVECTOR2 operator+() const { return *this; }
    D3DXVECTOR2 operator-() const { return D3DXVECTOR2(-x, -y); }
    D3DXVECTOR2 operator+(const D3DXVECTOR2 &v) const { return D3DXVECTOR2(x + v.x, y + v.y); }
    D3DXVECTOR2 operator-(const D3DXVECTOR2 &v) const { return D3DXVECTOR2(x - v.x, y - v.y); }
    D3DXVECTOR2 operator*(FLOAT f) const { return D3DXVECTOR2(x * f, y * f); }
    D3DXVECTOR2 operator/(FLOAT f) const { FLOAT i = 1.0f / f; return D3DXVECTOR2(x * i, y * i); }
    friend D3DXVECTOR2 operator*(FLOAT f, const D3DXVECTOR2 &v) { return D3DXVECTOR2(f * v.x, f * v.y); }
    BOOL operator==(const D3DXVECTOR2 &v) const { return x == v.x && y == v.y; }
    BOOL operator!=(const D3DXVECTOR2 &v) const { return x != v.x || y != v.y; }
};

struct D3DXVECTOR3 : public D3DVECTOR {
    D3DXVECTOR3() {}
    D3DXVECTOR3(const D3DVECTOR &v) { x = v.x; y = v.y; z = v.z; }
    D3DXVECTOR3(FLOAT fx, FLOAT fy, FLOAT fz) { x = fx; y = fy; z = fz; }
    explicit D3DXVECTOR3(const FLOAT *f) { x = f[0]; y = f[1]; z = f[2]; }
    operator FLOAT *() { return &x; }
    operator const FLOAT *() const { return &x; }
    D3DXVECTOR3 &operator+=(const D3DXVECTOR3 &v) { x += v.x; y += v.y; z += v.z; return *this; }
    D3DXVECTOR3 &operator-=(const D3DXVECTOR3 &v) { x -= v.x; y -= v.y; z -= v.z; return *this; }
    D3DXVECTOR3 &operator*=(FLOAT f) { x *= f; y *= f; z *= f; return *this; }
    D3DXVECTOR3 &operator/=(FLOAT f) { FLOAT i = 1.0f / f; x *= i; y *= i; z *= i; return *this; }
    D3DXVECTOR3 operator+() const { return *this; }
    D3DXVECTOR3 operator-() const { return D3DXVECTOR3(-x, -y, -z); }
    D3DXVECTOR3 operator+(const D3DXVECTOR3 &v) const { return D3DXVECTOR3(x + v.x, y + v.y, z + v.z); }
    D3DXVECTOR3 operator-(const D3DXVECTOR3 &v) const { return D3DXVECTOR3(x - v.x, y - v.y, z - v.z); }
    D3DXVECTOR3 operator*(FLOAT f) const { return D3DXVECTOR3(x * f, y * f, z * f); }
    D3DXVECTOR3 operator/(FLOAT f) const { FLOAT i = 1.0f / f; return D3DXVECTOR3(x * i, y * i, z * i); }
    friend D3DXVECTOR3 operator*(FLOAT f, const D3DXVECTOR3 &v) { return D3DXVECTOR3(f * v.x, f * v.y, f * v.z); }
    BOOL operator==(const D3DXVECTOR3 &v) const { return x == v.x && y == v.y && z == v.z; }
    BOOL operator!=(const D3DXVECTOR3 &v) const { return x != v.x || y != v.y || z != v.z; }
};

struct D3DXVECTOR4 {
    FLOAT x, y, z, w;
    D3DXVECTOR4() {}
    D3DXVECTOR4(FLOAT fx, FLOAT fy, FLOAT fz, FLOAT fw) : x(fx), y(fy), z(fz), w(fw) {}
    explicit D3DXVECTOR4(const FLOAT *f) : x(f[0]), y(f[1]), z(f[2]), w(f[3]) {}
    operator FLOAT *() { return &x; }
    operator const FLOAT *() const { return &x; }
    D3DXVECTOR4 &operator+=(const D3DXVECTOR4 &v) { x += v.x; y += v.y; z += v.z; w += v.w; return *this; }
    D3DXVECTOR4 &operator-=(const D3DXVECTOR4 &v) { x -= v.x; y -= v.y; z -= v.z; w -= v.w; return *this; }
    D3DXVECTOR4 &operator*=(FLOAT f) { x *= f; y *= f; z *= f; w *= f; return *this; }
    D3DXVECTOR4 &operator/=(FLOAT f) { FLOAT i = 1.0f / f; x *= i; y *= i; z *= i; w *= i; return *this; }
    D3DXVECTOR4 operator+() const { return *this; }
    D3DXVECTOR4 operator-() const { return D3DXVECTOR4(-x, -y, -z, -w); }
    D3DXVECTOR4 operator+(const D3DXVECTOR4 &v) const { return D3DXVECTOR4(x + v.x, y + v.y, z + v.z, w + v.w); }
    D3DXVECTOR4 operator-(const D3DXVECTOR4 &v) const { return D3DXVECTOR4(x - v.x, y - v.y, z - v.z, w - v.w); }
    D3DXVECTOR4 operator*(FLOAT f) const { return D3DXVECTOR4(x * f, y * f, z * f, w * f); }
    D3DXVECTOR4 operator/(FLOAT f) const { FLOAT i = 1.0f / f; return D3DXVECTOR4(x * i, y * i, z * i, w * i); }
    friend D3DXVECTOR4 operator*(FLOAT f, const D3DXVECTOR4 &v) { return D3DXVECTOR4(f * v.x, f * v.y, f * v.z, f * v.w); }
    BOOL operator==(const D3DXVECTOR4 &v) const { return x == v.x && y == v.y && z == v.z && w == v.w; }
    BOOL operator!=(const D3DXVECTOR4 &v) const { return !(*this == v); }
};

struct D3DXMATRIX : public D3DMATRIX {
    D3DXMATRIX() {}
    D3DXMATRIX(const D3DMATRIX &m) { *(D3DMATRIX *)this = m; }
    explicit D3DXMATRIX(const FLOAT *f) { for (int i = 0; i < 16; i++) (&_11)[i] = f[i]; }
    D3DXMATRIX(FLOAT f11, FLOAT f12, FLOAT f13, FLOAT f14, FLOAT f21, FLOAT f22, FLOAT f23, FLOAT f24,
               FLOAT f31, FLOAT f32, FLOAT f33, FLOAT f34, FLOAT f41, FLOAT f42, FLOAT f43, FLOAT f44)
    {
        _11 = f11; _12 = f12; _13 = f13; _14 = f14; _21 = f21; _22 = f22; _23 = f23; _24 = f24;
        _31 = f31; _32 = f32; _33 = f33; _34 = f34; _41 = f41; _42 = f42; _43 = f43; _44 = f44;
    }
    FLOAT &operator()(UINT r, UINT c) { return m[r][c]; }
    FLOAT operator()(UINT r, UINT c) const { return m[r][c]; }
    operator FLOAT *() { return &_11; }
    operator const FLOAT *() const { return &_11; }
    D3DXMATRIX &operator*=(const D3DXMATRIX &b);
    D3DXMATRIX &operator+=(const D3DXMATRIX &b) { for (int i = 0; i < 16; i++) (&_11)[i] += (&b._11)[i]; return *this; }
    D3DXMATRIX &operator-=(const D3DXMATRIX &b) { for (int i = 0; i < 16; i++) (&_11)[i] -= (&b._11)[i]; return *this; }
    D3DXMATRIX &operator*=(FLOAT f) { for (int i = 0; i < 16; i++) (&_11)[i] *= f; return *this; }
    D3DXMATRIX &operator/=(FLOAT f) { return *this *= 1.0f / f; }
    D3DXMATRIX operator+() const { return *this; }
    D3DXMATRIX operator-() const { D3DXMATRIX r(*this); r *= -1.0f; return r; }
    D3DXMATRIX operator*(const D3DXMATRIX &b) const { D3DXMATRIX r(*this); r *= b; return r; }
    D3DXMATRIX operator+(const D3DXMATRIX &b) const { D3DXMATRIX r(*this); r += b; return r; }
    D3DXMATRIX operator-(const D3DXMATRIX &b) const { D3DXMATRIX r(*this); r -= b; return r; }
    D3DXMATRIX operator*(FLOAT f) const { D3DXMATRIX r(*this); r *= f; return r; }
    D3DXMATRIX operator/(FLOAT f) const { D3DXMATRIX r(*this); r /= f; return r; }
    friend D3DXMATRIX operator*(FLOAT f, const D3DXMATRIX &m) { return m * f; }
    BOOL operator==(const D3DXMATRIX &b) const { for (int i = 0; i < 16; i++) if ((&_11)[i] != (&b._11)[i]) return FALSE; return TRUE; }
    BOOL operator!=(const D3DXMATRIX &b) const { return !(*this == b); }
};

struct D3DXQUATERNION {
    FLOAT x, y, z, w;
    D3DXQUATERNION() {}
    D3DXQUATERNION(FLOAT fx, FLOAT fy, FLOAT fz, FLOAT fw) : x(fx), y(fy), z(fz), w(fw) {}
    operator FLOAT *() { return &x; }
    operator const FLOAT *() const { return &x; }
};

struct D3DXPLANE {
    FLOAT a, b, c, d;
    D3DXPLANE() {}
    D3DXPLANE(FLOAT fa, FLOAT fb, FLOAT fc, FLOAT fd) : a(fa), b(fb), c(fc), d(fd) {}
    operator FLOAT *() { return &a; }
    operator const FLOAT *() const { return &a; }
};

struct D3DXCOLOR {
    FLOAT r, g, b, a;
    D3DXCOLOR() {}
    D3DXCOLOR(DWORD argb)
    {
        const FLOAT f = 1.0f / 255.0f;
        r = f * (FLOAT)(BYTE)(argb >> 16); g = f * (FLOAT)(BYTE)(argb >> 8);
        b = f * (FLOAT)(BYTE)argb; a = f * (FLOAT)(BYTE)(argb >> 24);
    }
    D3DXCOLOR(const D3DCOLORVALUE &c) : r(c.r), g(c.g), b(c.b), a(c.a) {}
    D3DXCOLOR(FLOAT fr, FLOAT fg, FLOAT fb, FLOAT fa) : r(fr), g(fg), b(fb), a(fa) {}
    operator DWORD() const
    {
        DWORD R = r >= 1.0f ? 0xff : r <= 0.0f ? 0 : (DWORD)(r * 255.0f + 0.5f);
        DWORD G = g >= 1.0f ? 0xff : g <= 0.0f ? 0 : (DWORD)(g * 255.0f + 0.5f);
        DWORD B = b >= 1.0f ? 0xff : b <= 0.0f ? 0 : (DWORD)(b * 255.0f + 0.5f);
        DWORD A = a >= 1.0f ? 0xff : a <= 0.0f ? 0 : (DWORD)(a * 255.0f + 0.5f);
        return (A << 24) | (R << 16) | (G << 8) | B;
    }
    operator FLOAT *() { return &r; }
    operator const FLOAT *() const { return &r; }
    operator D3DCOLORVALUE *() { return (D3DCOLORVALUE *)&r; }
    operator const D3DCOLORVALUE *() const { return (const D3DCOLORVALUE *)&r; }
    operator D3DCOLORVALUE &() { return *(D3DCOLORVALUE *)&r; }
    operator const D3DCOLORVALUE &() const { return *(const D3DCOLORVALUE *)&r; }
    D3DXCOLOR &operator+=(const D3DXCOLOR &c) { r += c.r; g += c.g; b += c.b; a += c.a; return *this; }
    D3DXCOLOR &operator-=(const D3DXCOLOR &c) { r -= c.r; g -= c.g; b -= c.b; a -= c.a; return *this; }
    D3DXCOLOR &operator*=(FLOAT f) { r *= f; g *= f; b *= f; a *= f; return *this; }
    D3DXCOLOR operator+(const D3DXCOLOR &c) const { return D3DXCOLOR(r + c.r, g + c.g, b + c.b, a + c.a); }
    D3DXCOLOR operator-(const D3DXCOLOR &c) const { return D3DXCOLOR(r - c.r, g - c.g, b - c.b, a - c.a); }
    D3DXCOLOR operator*(FLOAT f) const { return D3DXCOLOR(r * f, g * f, b * f, a * f); }
    friend D3DXCOLOR operator*(FLOAT f, const D3DXCOLOR &c) { return c * f; }
};
#else
typedef struct D3DXVECTOR2 { FLOAT x, y; } D3DXVECTOR2;
typedef D3DVECTOR D3DXVECTOR3;
typedef struct D3DXVECTOR4 { FLOAT x, y, z, w; } D3DXVECTOR4;
typedef D3DMATRIX D3DXMATRIX;
typedef struct D3DXQUATERNION { FLOAT x, y, z, w; } D3DXQUATERNION;
typedef struct D3DXPLANE { FLOAT a, b, c, d; } D3DXPLANE;
typedef struct D3DXCOLOR { FLOAT r, g, b, a; } D3DXCOLOR;
#endif

typedef D3DXVECTOR2 *LPD3DXVECTOR2;
typedef D3DXVECTOR3 *LPD3DXVECTOR3;
typedef D3DXVECTOR4 *LPD3DXVECTOR4;
typedef D3DXMATRIX *LPD3DXMATRIX;
typedef D3DXQUATERNION *LPD3DXQUATERNION;
typedef D3DXPLANE *LPD3DXPLANE;
typedef D3DXCOLOR *LPD3DXCOLOR;

#ifdef __cplusplus
extern "C" {
#endif

/* vectors */
FLOAT D3DXVec3Length(const D3DXVECTOR3 *v);
FLOAT D3DXVec3LengthSq(const D3DXVECTOR3 *v);
FLOAT D3DXVec3Dot(const D3DXVECTOR3 *a, const D3DXVECTOR3 *b);
D3DXVECTOR3 *D3DXVec3Cross(D3DXVECTOR3 *out, const D3DXVECTOR3 *a, const D3DXVECTOR3 *b);
D3DXVECTOR3 *D3DXVec3Normalize(D3DXVECTOR3 *out, const D3DXVECTOR3 *v);
D3DXVECTOR3 *D3DXVec3Minimize(D3DXVECTOR3 *out, const D3DXVECTOR3 *a, const D3DXVECTOR3 *b);
D3DXVECTOR3 *D3DXVec3Maximize(D3DXVECTOR3 *out, const D3DXVECTOR3 *a, const D3DXVECTOR3 *b);
D3DXVECTOR4 *D3DXVec3Transform(D3DXVECTOR4 *out, const D3DXVECTOR3 *v, const D3DXMATRIX *m);
D3DXVECTOR3 *D3DXVec3TransformCoord(D3DXVECTOR3 *out, const D3DXVECTOR3 *v, const D3DXMATRIX *m);
D3DXVECTOR3 *D3DXVec3TransformNormal(D3DXVECTOR3 *out, const D3DXVECTOR3 *v, const D3DXMATRIX *m);
D3DXVECTOR3 *D3DXVec3Project(D3DXVECTOR3 *out, const D3DXVECTOR3 *v, const D3DVIEWPORT8 *vp,
                             const D3DXMATRIX *proj, const D3DXMATRIX *view, const D3DXMATRIX *world);
D3DXVECTOR4 *D3DXVec4Transform(D3DXVECTOR4 *out, const D3DXVECTOR4 *v, const D3DXMATRIX *m);

/* matrices */
D3DXMATRIX *D3DXMatrixIdentity(D3DXMATRIX *out);
D3DXMATRIX *D3DXMatrixMultiply(D3DXMATRIX *out, const D3DXMATRIX *a, const D3DXMATRIX *b);
D3DXMATRIX *D3DXMatrixTranspose(D3DXMATRIX *out, const D3DXMATRIX *m);
D3DXMATRIX *D3DXMatrixInverse(D3DXMATRIX *out, FLOAT *det, const D3DXMATRIX *m);
D3DXMATRIX *D3DXMatrixTranslation(D3DXMATRIX *out, FLOAT x, FLOAT y, FLOAT z);
D3DXMATRIX *D3DXMatrixScaling(D3DXMATRIX *out, FLOAT x, FLOAT y, FLOAT z);
D3DXMATRIX *D3DXMatrixRotationX(D3DXMATRIX *out, FLOAT angle);
D3DXMATRIX *D3DXMatrixRotationY(D3DXMATRIX *out, FLOAT angle);
D3DXMATRIX *D3DXMatrixRotationZ(D3DXMATRIX *out, FLOAT angle);
D3DXMATRIX *D3DXMatrixRotationAxis(D3DXMATRIX *out, const D3DXVECTOR3 *axis, FLOAT angle);
D3DXMATRIX *D3DXMatrixRotationQuaternion(D3DXMATRIX *out, const D3DXQUATERNION *q);
D3DXMATRIX *D3DXMatrixRotationYawPitchRoll(D3DXMATRIX *out, FLOAT yaw, FLOAT pitch, FLOAT roll);
D3DXMATRIX *D3DXMatrixLookAtLH(D3DXMATRIX *out, const D3DXVECTOR3 *eye, const D3DXVECTOR3 *at,
                               const D3DXVECTOR3 *up);
D3DXMATRIX *D3DXMatrixPerspectiveFovLH(D3DXMATRIX *out, FLOAT fovy, FLOAT aspect, FLOAT zn, FLOAT zf);
D3DXMATRIX *D3DXMatrixOrthoLH(D3DXMATRIX *out, FLOAT w, FLOAT h, FLOAT zn, FLOAT zf);

/* quaternions, colors */
D3DXQUATERNION *D3DXQuaternionRotationAxis(D3DXQUATERNION *out, const D3DXVECTOR3 *axis, FLOAT angle);
D3DXCOLOR *D3DXColorAdd(D3DXCOLOR *out, const D3DXCOLOR *a, const D3DXCOLOR *b);

#ifdef __cplusplus
}

inline D3DXMATRIX &D3DXMATRIX::operator*=(const D3DXMATRIX &b)
{
    D3DXMatrixMultiply(this, this, &b);
    return *this;
}
#endif

#endif /* DFSRC_D3DX8MATH_H */
