// Vector.h : Stan Melax's 3D vector (the vector.h of his polygon reduction
// demo, Game Developer, 1998). The functions are out of line (Vector.cpp);
// the linker removed those that nothing calls.
//

#if !defined(AFX_VECTOR_H__TRNGEN__INCLUDED_)
#define AFX_VECTOR_H__TRNGEN__INCLUDED_

class Vector
{
public:
	Vector(float _x = 0.0f, float _y = 0.0f, float _z = 0.0f)
	{
		x = _x;
		y = _y;
		z = _z;
	}

	float x, y, z;
};

float sqr(float a);
float magnitude(Vector v);
Vector normalize(Vector v);
Vector operator-(Vector v1, Vector v2);
Vector operator-(Vector v);
float operator^(Vector v1, Vector v2);		// the dot product
Vector operator*(Vector v1, Vector v2);		// the cross product

#endif // !defined(AFX_VECTOR_H__TRNGEN__INCLUDED_)
