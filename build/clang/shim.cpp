// build/clang/shim.cpp -- what clang's code calls and the Visual C++ 6
// runtime (libcmt.lib) does not have. Linked into the clang build only.
#include <stddef.h>

// cl 12.00 has no operator new[] and delete[] of their own: an array new
// calls operator new. clang calls the array forms.
void *operator new(size_t n);
void operator delete(void *p);
void *operator new[](size_t n) { return operator new(n); }
void operator delete[](void *p) { operator delete(p); }
