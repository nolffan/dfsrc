// Vector.cpp : Stan Melax's 3D vector functions (the retail code at
// 0x406f20..0x4070b0). Compiled with VC6 RTM, /G6, without the precompiled
// header (build.mk, .dsp).
//

#include <math.h>
#include "Vector.h"

float sqr(float a)
{
	return a * a;
}

float magnitude(Vector v)
{
	return (float)sqrt(sqr(v.x) + sqr(v.y) + sqr(v.z));
}

// NovaLogic removed Melax's message for a zero vector: only its d = 0.1
// stays
Vector normalize(Vector v)
{
	float d = magnitude(v);

	if (d == 0)
		d = 0.1f;
	v.x /= d;
	v.y /= d;
	v.z /= d;
	return v;
}

Vector operator-(Vector v1, Vector v2)
{
	return Vector(v1.x - v2.x, v1.y - v2.y, v1.z - v2.z);
}

Vector operator-(Vector v)
{
	return Vector(-v.x, -v.y, -v.z);
}

float operator^(Vector v1, Vector v2)
{
	return v1.x * v2.x + v1.y * v2.y + v1.z * v2.z;
}

Vector operator*(Vector v1, Vector v2)
{
	return Vector(v1.y * v2.z - v1.z * v2.y, v1.z * v2.x - v1.x * v2.z,
		v1.x * v2.y - v1.y * v2.x);
}
