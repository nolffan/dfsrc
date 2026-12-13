/* dfsrc_compat.h -- what a modern compiler (clang) needs that Visual C++ 6
 * did not (build/clang/, README.md's step 1). With cl 12.00 each macro is
 * empty, thus the code of the Visual C++ build does not change.
 *
 * DFSRC_SPEC x DFSRC_SPEC_INIT: the definition of a static member of a
 * template for one type (an explicit specialization). cl 12.00 takes it
 * without "template<>"; the standard needs "template<>", and then an
 * initializer, without which it is only a declaration.
 */
#ifndef DFSRC_COMPAT_H
#define DFSRC_COMPAT_H

#if defined(__clang__) || defined(__GNUC__)
#define DFSRC_SPEC template<>
#define DFSRC_SPEC_INIT {}
#else
#define DFSRC_SPEC
#define DFSRC_SPEC_INIT
#endif

#endif /* DFSRC_COMPAT_H */
