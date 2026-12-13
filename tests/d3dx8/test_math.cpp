// tests/d3dx8/test_math.cpp -- checks of src/platform/d3dx8/math.c
// against the formulas that the DirectX 8 documentation gives and against
// identities (M * M^-1 = I, a rotation keeps lengths, ...).
//
//   tests/d3dx8/run.sh
#include <windows.h>
#include "d3dx8math.h"

#include <stdio.h>
#include <stdlib.h>

static int g_Fail, g_Count;

static void check(bool ok, const char *what, int line)
{
    g_Count++;
    if (!ok) {
        g_Fail++;
        printf("FAIL line %d: %s\n", line, what);
    }
}
#define CHECK(x) check((x), #x, __LINE__)

static bool near(float a, float b, float eps = 1e-5f) { return fabsf(a - b) <= eps * (1.0f + fabsf(a) + fabsf(b)); }
static bool near3(const D3DXVECTOR3 &a, float x, float y, float z) { return near(a.x, x) && near(a.y, y) && near(a.z, z); }
static bool nearm(const D3DXMATRIX &a, const D3DXMATRIX &b)
{
    for (int i = 0; i < 16; i++)
        if (!near((&a._11)[i], (&b._11)[i], 1e-4f))
            return false;
    return true;
}

static D3DXMATRIX sample()
{
    return D3DXMATRIX(2, 0.5f, 0, 0, -1, 3, 0.25f, 0, 0.5f, 0, 1.5f, 0, 4, -2, 7, 1);
}

int main()
{
    D3DXVECTOR3 a(1, 2, 3), b(-4, 5, 0.5f), r;
    D3DXMATRIX m, n, i, id;
    D3DXMatrixIdentity(&id);

    // vectors
    CHECK(near(D3DXVec3Length(&a), sqrtf(14.0f)));
    CHECK(near(D3DXVec3LengthSq(&a), 14.0f));
    CHECK(near(D3DXVec3Dot(&a, &b), -4 + 10 + 1.5f));
    D3DXVec3Cross(&r, &a, &b);
    CHECK(near3(r, 2 * 0.5f - 3 * 5, 3 * -4 - 1 * 0.5f, 1 * 5 - 2 * -4));
    r = a;
    D3DXVec3Cross(&r, &r, &b);  // output aliases input
    CHECK(near3(r, -14, -12.5f, 13));
    D3DXVECTOR3 x(1, 0, 0), y(0, 1, 0);
    D3DXVec3Cross(&r, &x, &y);
    CHECK(near3(r, 0, 0, 1));  // left-handed API, same cross product
    D3DXVec3Normalize(&r, &a);
    CHECK(near(D3DXVec3Length(&r), 1.0f));
    D3DXVECTOR3 zero(0, 0, 0);
    D3DXVec3Normalize(&r, &zero);
    CHECK(near3(r, 0, 0, 0));
    D3DXVec3Minimize(&r, &a, &b);
    CHECK(near3(r, -4, 2, 0.5f));
    D3DXVec3Maximize(&r, &a, &b);
    CHECK(near3(r, 1, 5, 3));
    CHECK(near3(a + b, -3, 7, 3.5f) && near3(a * 2, 2, 4, 6) && near3(-a, -1, -2, -3));

    // multiply, transpose, inverse
    m = sample();
    D3DXMatrixMultiply(&n, &m, &id);
    CHECK(nearm(n, m));
    D3DXMatrixMultiply(&n, &id, &m);
    CHECK(nearm(n, m));
    D3DXMATRIX t;
    D3DXMatrixTranspose(&t, &m);
    CHECK(t._12 == m._21 && t._41 == m._14 && t._34 == m._43);
    float det = 0;
    CHECK(D3DXMatrixInverse(&i, &det, &m) == &i);
    D3DXMatrixMultiply(&n, &m, &i);
    CHECK(nearm(n, id));
    D3DXMatrixMultiply(&n, &i, &m);
    CHECK(nearm(n, id));
    // det of the upper 3x3 (the 4th column is 0 0 0 1)
    CHECK(near(det, 2 * (3 * 1.5f - 0.25f * 0) - 0.5f * (-1 * 1.5f - 0.25f * 0.5f) + 0 * 0));
    D3DXMATRIX sing(1, 2, 3, 4, 2, 4, 6, 8, 0, 0, 1, 0, 0, 0, 0, 1);
    D3DXMATRIX keep = sing;
    CHECK(D3DXMatrixInverse(&keep, NULL, &sing) == NULL && keep == sing);
    // A * B by the operator, and the order: v * (A * B) = (v * A) * B
    D3DXMATRIX ra, rb;
    D3DXMatrixRotationX(&ra, 0.3f);
    D3DXMatrixTranslation(&rb, 1, 2, 3);
    D3DXVECTOR3 p1, p2;
    D3DXVec3TransformCoord(&p1, &a, &ra);
    D3DXVec3TransformCoord(&p1, &p1, &rb);
    n = ra * rb;
    D3DXVec3TransformCoord(&p2, &a, &n);
    CHECK(near3(p1, p2.x, p2.y, p2.z));

    // transforms
    D3DXMatrixTranslation(&m, 10, 20, 30);
    D3DXVec3TransformCoord(&r, &a, &m);
    CHECK(near3(r, 11, 22, 33));
    D3DXVec3TransformNormal(&r, &a, &m);
    CHECK(near3(r, 1, 2, 3));
    D3DXVECTOR4 v4;
    D3DXVec3Transform(&v4, &a, &m);
    CHECK(near(v4.w, 1.0f) && near(v4.x, 11));
    D3DXMatrixScaling(&m, 2, 3, 4);
    D3DXVec3TransformCoord(&r, &a, &m);
    CHECK(near3(r, 2, 6, 12));

    // rotations: the SDK's matrices (left-handed: positive angles turn
    // clockwise looking along the axis toward the origin)
    D3DXMatrixRotationZ(&m, D3DX_PI / 2);
    D3DXVec3TransformCoord(&r, &x, &m);
    CHECK(near3(r, 0, 1, 0));
    D3DXMatrixRotationX(&m, D3DX_PI / 2);
    D3DXVec3TransformCoord(&r, &y, &m);
    CHECK(near3(r, 0, 0, 1));
    D3DXVECTOR3 z(0, 0, 1);
    D3DXMatrixRotationY(&m, D3DX_PI / 2);
    D3DXVec3TransformCoord(&r, &z, &m);
    CHECK(near3(r, 1, 0, 0));
    // the axis rotation and the quaternion agree with the axis matrices
    D3DXMatrixRotationAxis(&n, &y, 0.7f);
    D3DXMatrixRotationY(&m, 0.7f);
    CHECK(nearm(n, m));
    D3DXQUATERNION q;
    D3DXVECTOR3 axis(1, 2, -0.5f);
    D3DXQuaternionRotationAxis(&q, &axis, 1.1f);
    D3DXMatrixRotationQuaternion(&m, &q);
    D3DXMatrixRotationAxis(&n, &axis, 1.1f);
    CHECK(nearm(m, n));
    D3DXVec3TransformCoord(&r, &a, &m);
    CHECK(near(D3DXVec3Length(&r), D3DXVec3Length(&a)));
    // yaw pitch roll = Rz(roll) * Rx(pitch) * Ry(yaw)
    D3DXMatrixRotationYawPitchRoll(&m, 0.4f, -0.2f, 0.9f);
    D3DXMATRIX rz, rx, ry;
    D3DXMatrixRotationZ(&rz, 0.9f);
    D3DXMatrixRotationX(&rx, -0.2f);
    D3DXMatrixRotationY(&ry, 0.4f);
    CHECK(nearm(m, rz * rx * ry));

    // view and projection (the formulas of the documentation)
    D3DXVECTOR3 eye(0, 0, -10), at(0, 0, 0), up(0, 1, 0);
    D3DXMatrixLookAtLH(&m, &eye, &at, &up);
    D3DXVec3TransformCoord(&r, &at, &m);
    CHECK(near3(r, 0, 0, 10));
    D3DXVec3TransformCoord(&r, &x, &m);
    CHECK(near3(r, 1, 0, 10));
    D3DXMatrixPerspectiveFovLH(&m, D3DX_PI / 2, 2.0f, 1.0f, 100.0f);
    CHECK(near(m._11, 0.5f) && near(m._22, 1.0f) && near(m._33, 100.0f / 99.0f) && m._34 == 1.0f
          && near(m._43, -100.0f / 99.0f) && m._44 == 0.0f);
    D3DXVECTOR3 nearp(0, 0, 1), farp(0, 0, 100);
    D3DXVec3TransformCoord(&r, &nearp, &m);
    CHECK(near(r.z, 0.0f, 1e-4f));
    D3DXVec3TransformCoord(&r, &farp, &m);
    CHECK(near(r.z, 1.0f));
    D3DXMatrixOrthoLH(&m, 4, 2, 0, 10);
    D3DXVECTOR3 o(2, 1, 10);
    D3DXVec3TransformCoord(&r, &o, &m);
    CHECK(near3(r, 1, 1, 1));

    // project: the center of the viewport, and a corner
    D3DVIEWPORT8 vp = {100, 50, 640, 480, 0.0f, 1.0f};
    D3DXMatrixIdentity(&id);
    D3DXVECTOR3 c(0, 0, 0.5f), corner(1, 1, 0);
    D3DXVec3Project(&r, &c, &vp, &id, &id, &id);
    CHECK(near3(r, 100 + 320, 50 + 240, 0.5f));
    D3DXVec3Project(&r, &corner, &vp, NULL, NULL, NULL);
    CHECK(near3(r, 100 + 640, 50, 0));

    // colors
    D3DXCOLOR col(0x80ff4000);
    CHECK(near(col.r, 1.0f) && near(col.g, 64 / 255.0f) && near(col.b, 0) && near(col.a, 128 / 255.0f));
    CHECK((DWORD)col == 0x80ff4000);
    D3DXCOLOR c1(0.25f, 0.5f, 0, 1), c2(0.5f, 0.25f, 1, 0), cs;
    D3DXColorAdd(&cs, &c1, &c2);
    CHECK(near(cs.r, 0.75f) && near(cs.g, 0.75f) && near(cs.b, 1) && near(cs.a, 1));
    CHECK(sizeof(D3DXMATRIX) == 64 && sizeof(D3DXVECTOR3) == 12 && sizeof(D3DXCOLOR) == 16);

    printf("%d checks, %d failed\n", g_Count, g_Fail);
    return g_Fail != 0;
}
