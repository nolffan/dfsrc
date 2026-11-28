// vecmath.h -- the vectors, places, matrices and the fixed-point arithmetic.
// Split out of object.h, which includes it (docs/DFBHD.md, "The shared
// headers": only its owner package changes it).

#ifndef VECMATH_H
#define VECMATH_H

struct VECTOR {
    int x, y, z;                                // 16.16 fixed point
};

// A position and its angles (0x18 bytes, OBJECT+0x08), copied as one block.
struct PLACE {
    VECTOR pos;
    VECTOR angle;                               // x is the yaw
};

// A position that is given by value (0x0c bytes). Its copy constructor is
// not inlined at a by-value argument (0x403060).
struct POINT3 {
    int x, y, z;
    POINT3(const VECTOR &v);
};

inline POINT3::POINT3(const VECTOR &v)
{
    x = v.x;
    y = v.y;
    z = v.z;
}

// A 64-byte transform matrix (made from a PLACE).
struct MATRIX {
    int m[16];
};

// (a * b) >> 16 and (a * b) >> 22 with a 64-bit product; the result is in
// eax.
#pragma warning(disable: 4035)
inline int FixedMul(int a, int b)
{
    __asm {
        mov eax, a
        imul b
        shrd eax, edx, 16
    }
}

inline int FixedMul22(int a, int b)
{
    __asm mov eax, a
    __asm imul b
    __asm shrd eax, edx, 22
}

// (a << 16) / b with a 64-bit dividend.
inline int FixedDiv(int a, int b)
{
    __asm {
        mov eax, a
        mov ecx, b
        cdq
        shld edx, eax, 16
        shl eax, 16
        idiv ecx
    }
}
#pragma warning(default: 4035)

#endif
