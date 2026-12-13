/* math.c -- the math of D3DX 8 that the game uses (d3dx8math.h), for the
 * builds without the DirectX 8.1 SDK. As the SDK: row vectors (v * M),
 * left-handed, D3DMATRIX row-major. Each function may be called with its
 * output equal to one of its inputs. tests/d3dx8/ checks them.
 */
#include "d3dx8math.h"

#include <string.h>

FLOAT D3DXVec3Length(const D3DXVECTOR3 *v)
{
    return sqrtf(v->x * v->x + v->y * v->y + v->z * v->z);
}

FLOAT D3DXVec3LengthSq(const D3DXVECTOR3 *v)
{
    return v->x * v->x + v->y * v->y + v->z * v->z;
}

FLOAT D3DXVec3Dot(const D3DXVECTOR3 *a, const D3DXVECTOR3 *b)
{
    return a->x * b->x + a->y * b->y + a->z * b->z;
}

D3DXVECTOR3 *D3DXVec3Cross(D3DXVECTOR3 *out, const D3DXVECTOR3 *a, const D3DXVECTOR3 *b)
{
    FLOAT x = a->y * b->z - a->z * b->y;
    FLOAT y = a->z * b->x - a->x * b->z;
    FLOAT z = a->x * b->y - a->y * b->x;
    out->x = x;
    out->y = y;
    out->z = z;
    return out;
}

/* a zero vector stays zero (as the SDK) */
D3DXVECTOR3 *D3DXVec3Normalize(D3DXVECTOR3 *out, const D3DXVECTOR3 *v)
{
    FLOAT len = D3DXVec3Length(v);
    if (len == 0.0f) {
        out->x = out->y = out->z = 0.0f;
    } else {
        FLOAT inv = 1.0f / len;
        out->x = v->x * inv;
        out->y = v->y * inv;
        out->z = v->z * inv;
    }
    return out;
}

D3DXVECTOR3 *D3DXVec3Minimize(D3DXVECTOR3 *out, const D3DXVECTOR3 *a, const D3DXVECTOR3 *b)
{
    out->x = a->x < b->x ? a->x : b->x;
    out->y = a->y < b->y ? a->y : b->y;
    out->z = a->z < b->z ? a->z : b->z;
    return out;
}

D3DXVECTOR3 *D3DXVec3Maximize(D3DXVECTOR3 *out, const D3DXVECTOR3 *a, const D3DXVECTOR3 *b)
{
    out->x = a->x > b->x ? a->x : b->x;
    out->y = a->y > b->y ? a->y : b->y;
    out->z = a->z > b->z ? a->z : b->z;
    return out;
}

D3DXVECTOR4 *D3DXVec3Transform(D3DXVECTOR4 *out, const D3DXVECTOR3 *v, const D3DXMATRIX *m)
{
    D3DXVECTOR4 r;
    r.x = v->x * m->_11 + v->y * m->_21 + v->z * m->_31 + m->_41;
    r.y = v->x * m->_12 + v->y * m->_22 + v->z * m->_32 + m->_42;
    r.z = v->x * m->_13 + v->y * m->_23 + v->z * m->_33 + m->_43;
    r.w = v->x * m->_14 + v->y * m->_24 + v->z * m->_34 + m->_44;
    *out = r;
    return out;
}

/* the point, with the division by w */
D3DXVECTOR3 *D3DXVec3TransformCoord(D3DXVECTOR3 *out, const D3DXVECTOR3 *v, const D3DXMATRIX *m)
{
    D3DXVECTOR4 r;
    FLOAT inv;
    D3DXVec3Transform(&r, v, m);
    inv = 1.0f / r.w;
    out->x = r.x * inv;
    out->y = r.y * inv;
    out->z = r.z * inv;
    return out;
}

/* the direction: no translation */
D3DXVECTOR3 *D3DXVec3TransformNormal(D3DXVECTOR3 *out, const D3DXVECTOR3 *v, const D3DXMATRIX *m)
{
    FLOAT x = v->x * m->_11 + v->y * m->_21 + v->z * m->_31;
    FLOAT y = v->x * m->_12 + v->y * m->_22 + v->z * m->_32;
    FLOAT z = v->x * m->_13 + v->y * m->_23 + v->z * m->_33;
    out->x = x;
    out->y = y;
    out->z = z;
    return out;
}

D3DXVECTOR4 *D3DXVec4Transform(D3DXVECTOR4 *out, const D3DXVECTOR4 *v, const D3DXMATRIX *m)
{
    D3DXVECTOR4 r;
    r.x = v->x * m->_11 + v->y * m->_21 + v->z * m->_31 + v->w * m->_41;
    r.y = v->x * m->_12 + v->y * m->_22 + v->z * m->_32 + v->w * m->_42;
    r.z = v->x * m->_13 + v->y * m->_23 + v->z * m->_33 + v->w * m->_43;
    r.w = v->x * m->_14 + v->y * m->_24 + v->z * m->_34 + v->w * m->_44;
    *out = r;
    return out;
}

/* world * view * proj, then the viewport. A null matrix is the identity. */
D3DXVECTOR3 *D3DXVec3Project(D3DXVECTOR3 *out, const D3DXVECTOR3 *v, const D3DVIEWPORT8 *vp,
                             const D3DXMATRIX *proj, const D3DXMATRIX *view, const D3DXMATRIX *world)
{
    D3DXMATRIX m;
    D3DXVECTOR3 p;
    D3DXMatrixIdentity(&m);
    if (world)
        D3DXMatrixMultiply(&m, &m, world);
    if (view)
        D3DXMatrixMultiply(&m, &m, view);
    if (proj)
        D3DXMatrixMultiply(&m, &m, proj);
    D3DXVec3TransformCoord(&p, v, &m);
    if (vp) {
        p.x = vp->X + (1.0f + p.x) * vp->Width / 2.0f;
        p.y = vp->Y + (1.0f - p.y) * vp->Height / 2.0f;
        p.z = vp->MinZ + p.z * (vp->MaxZ - vp->MinZ);
    }
    *out = p;
    return out;
}

D3DXMATRIX *D3DXMatrixIdentity(D3DXMATRIX *out)
{
    memset(out, 0, sizeof(*out));
    out->_11 = out->_22 = out->_33 = out->_44 = 1.0f;
    return out;
}

D3DXMATRIX *D3DXMatrixMultiply(D3DXMATRIX *out, const D3DXMATRIX *a, const D3DXMATRIX *b)
{
    D3DXMATRIX r;
    int i, j;
    for (i = 0; i < 4; i++)
        for (j = 0; j < 4; j++)
            r.m[i][j] = a->m[i][0] * b->m[0][j] + a->m[i][1] * b->m[1][j]
                      + a->m[i][2] * b->m[2][j] + a->m[i][3] * b->m[3][j];
    *out = r;
    return out;
}

D3DXMATRIX *D3DXMatrixTranspose(D3DXMATRIX *out, const D3DXMATRIX *m)
{
    D3DXMATRIX r;
    int i, j;
    for (i = 0; i < 4; i++)
        for (j = 0; j < 4; j++)
            r.m[i][j] = m->m[j][i];
    *out = r;
    return out;
}

/* by cofactors. A singular matrix: NULL, and out is not written (as the
 * SDK). det, when not NULL, gets the determinant. */
D3DXMATRIX *D3DXMatrixInverse(D3DXMATRIX *out, FLOAT *det, const D3DXMATRIX *m)
{
    const FLOAT *a = &m->_11;
    FLOAT inv[16], d;
    int i;

    inv[0] = a[5] * a[10] * a[15] - a[5] * a[11] * a[14] - a[9] * a[6] * a[15]
           + a[9] * a[7] * a[14] + a[13] * a[6] * a[11] - a[13] * a[7] * a[10];
    inv[4] = -a[4] * a[10] * a[15] + a[4] * a[11] * a[14] + a[8] * a[6] * a[15]
           - a[8] * a[7] * a[14] - a[12] * a[6] * a[11] + a[12] * a[7] * a[10];
    inv[8] = a[4] * a[9] * a[15] - a[4] * a[11] * a[13] - a[8] * a[5] * a[15]
           + a[8] * a[7] * a[13] + a[12] * a[5] * a[11] - a[12] * a[7] * a[9];
    inv[12] = -a[4] * a[9] * a[14] + a[4] * a[10] * a[13] + a[8] * a[5] * a[14]
            - a[8] * a[6] * a[13] - a[12] * a[5] * a[10] + a[12] * a[6] * a[9];
    inv[1] = -a[1] * a[10] * a[15] + a[1] * a[11] * a[14] + a[9] * a[2] * a[15]
           - a[9] * a[3] * a[14] - a[13] * a[2] * a[11] + a[13] * a[3] * a[10];
    inv[5] = a[0] * a[10] * a[15] - a[0] * a[11] * a[14] - a[8] * a[2] * a[15]
           + a[8] * a[3] * a[14] + a[12] * a[2] * a[11] - a[12] * a[3] * a[10];
    inv[9] = -a[0] * a[9] * a[15] + a[0] * a[11] * a[13] + a[8] * a[1] * a[15]
           - a[8] * a[3] * a[13] - a[12] * a[1] * a[11] + a[12] * a[3] * a[9];
    inv[13] = a[0] * a[9] * a[14] - a[0] * a[10] * a[13] - a[8] * a[1] * a[14]
            + a[8] * a[2] * a[13] + a[12] * a[1] * a[10] - a[12] * a[2] * a[9];
    inv[2] = a[1] * a[6] * a[15] - a[1] * a[7] * a[14] - a[5] * a[2] * a[15]
           + a[5] * a[3] * a[14] + a[13] * a[2] * a[7] - a[13] * a[3] * a[6];
    inv[6] = -a[0] * a[6] * a[15] + a[0] * a[7] * a[14] + a[4] * a[2] * a[15]
           - a[4] * a[3] * a[14] - a[12] * a[2] * a[7] + a[12] * a[3] * a[6];
    inv[10] = a[0] * a[5] * a[15] - a[0] * a[7] * a[13] - a[4] * a[1] * a[15]
            + a[4] * a[3] * a[13] + a[12] * a[1] * a[7] - a[12] * a[3] * a[5];
    inv[14] = -a[0] * a[5] * a[14] + a[0] * a[6] * a[13] + a[4] * a[1] * a[14]
            - a[4] * a[2] * a[13] - a[12] * a[1] * a[6] + a[12] * a[2] * a[5];
    inv[3] = -a[1] * a[6] * a[11] + a[1] * a[7] * a[10] + a[5] * a[2] * a[11]
           - a[5] * a[3] * a[10] - a[9] * a[2] * a[7] + a[9] * a[3] * a[6];
    inv[7] = a[0] * a[6] * a[11] - a[0] * a[7] * a[10] - a[4] * a[2] * a[11]
           + a[4] * a[3] * a[10] + a[8] * a[2] * a[7] - a[8] * a[3] * a[6];
    inv[11] = -a[0] * a[5] * a[11] + a[0] * a[7] * a[9] + a[4] * a[1] * a[11]
            - a[4] * a[3] * a[9] - a[8] * a[1] * a[7] + a[8] * a[3] * a[5];
    inv[15] = a[0] * a[5] * a[10] - a[0] * a[6] * a[9] - a[4] * a[1] * a[10]
            + a[4] * a[2] * a[9] + a[8] * a[1] * a[6] - a[8] * a[2] * a[5];

    d = a[0] * inv[0] + a[1] * inv[4] + a[2] * inv[8] + a[3] * inv[12];
    if (det)
        *det = d;
    if (d == 0.0f)
        return NULL;
    d = 1.0f / d;
    for (i = 0; i < 16; i++)
        (&out->_11)[i] = inv[i] * d;
    return out;
}

D3DXMATRIX *D3DXMatrixTranslation(D3DXMATRIX *out, FLOAT x, FLOAT y, FLOAT z)
{
    D3DXMatrixIdentity(out);
    out->_41 = x;
    out->_42 = y;
    out->_43 = z;
    return out;
}

D3DXMATRIX *D3DXMatrixScaling(D3DXMATRIX *out, FLOAT x, FLOAT y, FLOAT z)
{
    D3DXMatrixIdentity(out);
    out->_11 = x;
    out->_22 = y;
    out->_33 = z;
    return out;
}

D3DXMATRIX *D3DXMatrixRotationX(D3DXMATRIX *out, FLOAT angle)
{
    FLOAT s = sinf(angle), c = cosf(angle);
    D3DXMatrixIdentity(out);
    out->_22 = c;
    out->_23 = s;
    out->_32 = -s;
    out->_33 = c;
    return out;
}

D3DXMATRIX *D3DXMatrixRotationY(D3DXMATRIX *out, FLOAT angle)
{
    FLOAT s = sinf(angle), c = cosf(angle);
    D3DXMatrixIdentity(out);
    out->_11 = c;
    out->_13 = -s;
    out->_31 = s;
    out->_33 = c;
    return out;
}

D3DXMATRIX *D3DXMatrixRotationZ(D3DXMATRIX *out, FLOAT angle)
{
    FLOAT s = sinf(angle), c = cosf(angle);
    D3DXMatrixIdentity(out);
    out->_11 = c;
    out->_12 = s;
    out->_21 = -s;
    out->_22 = c;
    return out;
}

D3DXMATRIX *D3DXMatrixRotationAxis(D3DXMATRIX *out, const D3DXVECTOR3 *axis, FLOAT angle)
{
    D3DXVECTOR3 v;
    FLOAT s, c, t;
    D3DXVec3Normalize(&v, axis);
    s = sinf(angle);
    c = cosf(angle);
    t = 1.0f - c;
    D3DXMatrixIdentity(out);
    out->_11 = t * v.x * v.x + c;
    out->_12 = t * v.x * v.y + s * v.z;
    out->_13 = t * v.x * v.z - s * v.y;
    out->_21 = t * v.x * v.y - s * v.z;
    out->_22 = t * v.y * v.y + c;
    out->_23 = t * v.y * v.z + s * v.x;
    out->_31 = t * v.x * v.z + s * v.y;
    out->_32 = t * v.y * v.z - s * v.x;
    out->_33 = t * v.z * v.z + c;
    return out;
}

D3DXMATRIX *D3DXMatrixRotationQuaternion(D3DXMATRIX *out, const D3DXQUATERNION *q)
{
    FLOAT x = q->x, y = q->y, z = q->z, w = q->w;
    D3DXMatrixIdentity(out);
    out->_11 = 1.0f - 2.0f * (y * y + z * z);
    out->_12 = 2.0f * (x * y + z * w);
    out->_13 = 2.0f * (x * z - y * w);
    out->_21 = 2.0f * (x * y - z * w);
    out->_22 = 1.0f - 2.0f * (x * x + z * z);
    out->_23 = 2.0f * (y * z + x * w);
    out->_31 = 2.0f * (x * z + y * w);
    out->_32 = 2.0f * (y * z - x * w);
    out->_33 = 1.0f - 2.0f * (x * x + y * y);
    return out;
}

/* roll about Z, then pitch about X, then yaw about Y */
D3DXMATRIX *D3DXMatrixRotationYawPitchRoll(D3DXMATRIX *out, FLOAT yaw, FLOAT pitch, FLOAT roll)
{
    D3DXMATRIX m;
    D3DXMatrixRotationZ(out, roll);
    D3DXMatrixRotationX(&m, pitch);
    D3DXMatrixMultiply(out, out, &m);
    D3DXMatrixRotationY(&m, yaw);
    D3DXMatrixMultiply(out, out, &m);
    return out;
}

D3DXMATRIX *D3DXMatrixLookAtLH(D3DXMATRIX *out, const D3DXVECTOR3 *eye, const D3DXVECTOR3 *at,
                               const D3DXVECTOR3 *up)
{
    D3DXVECTOR3 xa, ya, za;
    za.x = at->x - eye->x;
    za.y = at->y - eye->y;
    za.z = at->z - eye->z;
    D3DXVec3Normalize(&za, &za);
    D3DXVec3Cross(&xa, up, &za);
    D3DXVec3Normalize(&xa, &xa);
    D3DXVec3Cross(&ya, &za, &xa);
    D3DXMatrixIdentity(out);
    out->_11 = xa.x; out->_12 = ya.x; out->_13 = za.x;
    out->_21 = xa.y; out->_22 = ya.y; out->_23 = za.y;
    out->_31 = xa.z; out->_32 = ya.z; out->_33 = za.z;
    out->_41 = -D3DXVec3Dot(&xa, eye);
    out->_42 = -D3DXVec3Dot(&ya, eye);
    out->_43 = -D3DXVec3Dot(&za, eye);
    return out;
}

D3DXMATRIX *D3DXMatrixPerspectiveFovLH(D3DXMATRIX *out, FLOAT fovy, FLOAT aspect, FLOAT zn, FLOAT zf)
{
    FLOAT ys = 1.0f / tanf(fovy / 2.0f);
    memset(out, 0, sizeof(*out));
    out->_11 = ys / aspect;
    out->_22 = ys;
    out->_33 = zf / (zf - zn);
    out->_34 = 1.0f;
    out->_43 = -zn * zf / (zf - zn);
    return out;
}

D3DXMATRIX *D3DXMatrixOrthoLH(D3DXMATRIX *out, FLOAT w, FLOAT h, FLOAT zn, FLOAT zf)
{
    D3DXMatrixIdentity(out);
    out->_11 = 2.0f / w;
    out->_22 = 2.0f / h;
    out->_33 = 1.0f / (zf - zn);
    out->_43 = zn / (zn - zf);
    return out;
}

D3DXQUATERNION *D3DXQuaternionRotationAxis(D3DXQUATERNION *out, const D3DXVECTOR3 *axis, FLOAT angle)
{
    D3DXVECTOR3 v;
    FLOAT s = sinf(angle / 2.0f);
    D3DXVec3Normalize(&v, axis);
    out->x = v.x * s;
    out->y = v.y * s;
    out->z = v.z * s;
    out->w = cosf(angle / 2.0f);
    return out;
}

D3DXCOLOR *D3DXColorAdd(D3DXCOLOR *out, const D3DXCOLOR *a, const D3DXCOLOR *b)
{
    out->r = a->r + b->r;
    out->g = a->g + b->g;
    out->b = a->b + b->b;
    out->a = a->a + b->a;
    return out;
}
