#define __CONCAT(x,y) x ## y
#define __MATH_PRECNAME(name,r) __CONCAT(name,r)
#define __DECL_SIMD_cosf
#define __DECL_SIMD_sin __attribute__ ((__simd__ ("notinbranch")))
#define __THROW __attribute__ ((__nothrow__ , __leaf__))
#define _Mdouble_ double
#define __SIMD_DECL(function) __CONCAT (__DECL_SIMD_, function)
#define __MATHCALL_VEC(function, suffix, args) __SIMD_DECL (__MATH_PRECNAME (function, suffix)) __MATHCALL (function, suffix, args)
#define __MATHCALL(function,suffix, args) __MATHDECL (_Mdouble_,function,suffix, args)
#define __MATHDECL(type, function,suffix, args) __MATHDECL_1(type, function,suffix, args); __MATHDECL_1(type, __CONCAT(__,function),suffix, args)
#define __MATHDECL_1_IMPL(type, function, suffix, args) extern type __MATH_PRECNAME(function,suffix) args __THROW
#define __MATHDECL_1(type, function, suffix, args) __MATHDECL_1_IMPL(type, function, suffix, args)
__MATHCALL_VEC (cos,, (_Mdouble_ __x));
__MATHCALL_VEC (cos, f, (_Mdouble_ __x));
__MATHCALL_VEC (sin,, (_Mdouble_ __x));
__MATHCALL (tan,, (_Mdouble_ __x));
__MATHCALL (atan2,, (_Mdouble_ __y, _Mdouble_ __x));
#undef _Mdouble_
#define _Mdouble_ float
__MATHCALL_VEC (cos, f, (_Mdouble_ __x));
__MATHCALL (atan2,f, (_Mdouble_ __y, _Mdouble_ __x));
#define cosl 1 + 2
#define __sinl sinl_alias
__MATHCALL_VEC (cos, l, (_Mdouble_ __x));
__MATHCALL (sin, l, (_Mdouble_ __x));
#define PAIR a, b
#define LP (
#define FN(x) [x]
__MATHCALL (f1,, (PAIR));
__MATHCALL (f2,, PAIR);
__MATHCALL (f3,, FN);
__MATHCALL (f4,, FN (1));
__MATHCALL (FN,, (2));
__MATHCALL (f5, FN, (2));
__MATHCALL (__MATHCALL,, (2));
__MATHCALL (f6, /* comment */ , (int a, int b));
__MATHCALL (,, (int));
__MATHCALL (, g, (int));
__MATHCALL (1, 2, (int));
__MATHCALL (a b, c, (int));
__MATHCALL (a, b c, (int));
int tail_deep1;
