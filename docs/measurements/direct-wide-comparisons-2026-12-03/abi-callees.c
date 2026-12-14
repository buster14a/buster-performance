typedef unsigned long L;
typedef unsigned __int128 U;
typedef __int128 S;
struct Triple { L lo, hi, check; };
static U mix(U a, U b, L n, L sum) { return ((a ^ b) + n) ^ ((U)sum << 64); }
U take0(U a,double d,U b,L n) { return mix(a, b, n, (L)d); }
U take1(L x0,U a,double d,U b,L n) { return mix(a, b, n, x0 + (L)d); }
U take2(L x0,L x1,U a,double d,U b,L n) { return mix(a, b, n, x0 + x1 + (L)d); }
U take3(L x0,L x1,L x2,U a,double d,U b,L n) { return mix(a, b, n, x0 + x1 + x2 + (L)d); }
U take4(L x0,L x1,L x2,L x3,U a,double d,U b,L n) { return mix(a, b, n, x0 + x1 + x2 + x3 + (L)d); }
U take5(L x0,L x1,L x2,L x3,L x4,U a,double d,U b,L n) { return mix(a, b, n, x0 + x1 + x2 + x3 + x4 + (L)d); }
U take6(L x0,L x1,L x2,L x3,L x4,L x5,U a,double d,U b,L n) { return mix(a, b, n, x0 + x1 + x2 + x3 + x4 + x5 + (L)d); }
U take7(L x0,L x1,L x2,L x3,L x4,L x5,L x6,U a,double d,U b,L n) { return mix(a, b, n, x0 + x1 + x2 + x3 + x4 + x5 + x6 + (L)d); }
U take8(L x0,L x1,L x2,L x3,L x4,L x5,L x6,L x7,U a,double d,U b,L n) { return mix(a, b, n, x0 + x1 + x2 + x3 + x4 + x5 + x6 + x7 + (L)d); }
U variable1(L x0,...) { __builtin_va_list ap; __builtin_va_start(ap,x0); L p=__builtin_va_arg(ap,L); U a=__builtin_va_arg(ap,U); L k=__builtin_va_arg(ap,L); U b=__builtin_va_arg(ap,U); __builtin_va_end(ap); return mix(a,b,p,k); }
U variable2(L x0,L x1,...) { __builtin_va_list ap; __builtin_va_start(ap,x1); L p=__builtin_va_arg(ap,L); U a=__builtin_va_arg(ap,U); L k=__builtin_va_arg(ap,L); U b=__builtin_va_arg(ap,U); __builtin_va_end(ap); return mix(a,b,p,k); }
U variable3(L x0,L x1,L x2,...) { __builtin_va_list ap; __builtin_va_start(ap,x2); L p=__builtin_va_arg(ap,L); U a=__builtin_va_arg(ap,U); L k=__builtin_va_arg(ap,L); U b=__builtin_va_arg(ap,U); __builtin_va_end(ap); return mix(a,b,p,k); }
U variable4(L x0,L x1,L x2,L x3,...) { __builtin_va_list ap; __builtin_va_start(ap,x3); L p=__builtin_va_arg(ap,L); U a=__builtin_va_arg(ap,U); L k=__builtin_va_arg(ap,L); U b=__builtin_va_arg(ap,U); __builtin_va_end(ap); return mix(a,b,p,k); }
U variable5(L x0,L x1,L x2,L x3,L x4,...) { __builtin_va_list ap; __builtin_va_start(ap,x4); L p=__builtin_va_arg(ap,L); U a=__builtin_va_arg(ap,U); L k=__builtin_va_arg(ap,L); U b=__builtin_va_arg(ap,U); __builtin_va_end(ap); return mix(a,b,p,k); }
U variable6(L x0,L x1,L x2,L x3,L x4,L x5,...) { __builtin_va_list ap; __builtin_va_start(ap,x5); L p=__builtin_va_arg(ap,L); U a=__builtin_va_arg(ap,U); L k=__builtin_va_arg(ap,L); U b=__builtin_va_arg(ap,U); __builtin_va_end(ap); return mix(a,b,p,k); }
U variable7(L x0,L x1,L x2,L x3,L x4,L x5,L x6,...) { __builtin_va_list ap; __builtin_va_start(ap,x6); L p=__builtin_va_arg(ap,L); U a=__builtin_va_arg(ap,U); L k=__builtin_va_arg(ap,L); U b=__builtin_va_arg(ap,U); __builtin_va_end(ap); return mix(a,b,p,k); }
U variable8(L x0,L x1,L x2,L x3,L x4,L x5,L x6,L x7,...) { __builtin_va_list ap; __builtin_va_start(ap,x7); L p=__builtin_va_arg(ap,L); U a=__builtin_va_arg(ap,U); L k=__builtin_va_arg(ap,L); U b=__builtin_va_arg(ap,U); __builtin_va_end(ap); return mix(a,b,p,k); }
struct Triple make_triple(U a, U b, L k) { struct Triple t = {(L)a, (L)(b>>64), k}; return t; }
U convert_signed(long a) { return a; }
U convert_unsigned(unsigned long a) { return a; }
U passed_indirect(U (*fn)(U,U,L), U a, U b, L k) { return fn(a,b,k); }
U indirect_target(U a,U b,L k) { return mix(a,b,k,7); }
