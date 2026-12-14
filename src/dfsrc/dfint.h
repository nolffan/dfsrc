/* dfint.h -- ints that hold a pointer (docs/PORTING.md, 64-bit).
 *
 * The game keeps pointers in ints in many places (fields, variables,
 * arguments, results: 32-bit Windows made no difference). Those
 * declarations are:
 *   DFINT    for an int
 *   DFUINT   for an unsigned int
 *   DFDWORD  for a DWORD
 * Where pointers are 4 bytes (Visual C++ 6, clang for 32-bit Windows or
 * Linux) each is exactly the type that it replaces, so that code does not
 * change at all; where they are 8 bytes, the pointer-sized int.
 */
#ifndef DFINT_H
#define DFINT_H

#if defined(__SIZEOF_POINTER__) && __SIZEOF_POINTER__ == 8
typedef __INTPTR_TYPE__ DFINT;
typedef __UINTPTR_TYPE__ DFUINT;
#define DFDWORD DFUINT
#else
typedef int DFINT;
typedef unsigned int DFUINT;
#define DFDWORD DWORD
#endif

#endif /* DFINT_H */
