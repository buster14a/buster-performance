unsigned char probe[] = {173,
#ifndef __has_builtin
2,
#elif __has_builtin(__builtin_exp10)
1,
#else
0,
#endif
#ifndef __has_constexpr_builtin
2,
#elif __has_constexpr_builtin(__builtin_exp10)
1,
#else
0,
#endif
#ifndef __has_builtin
2,
#elif __has_builtin(__builtin_exp10f)
1,
#else
0,
#endif
#ifndef __has_constexpr_builtin
2,
#elif __has_constexpr_builtin(__builtin_exp10f)
1,
#else
0,
#endif
#ifndef __has_builtin
2,
#elif __has_builtin(__builtin_exp10l)
1,
#else
0,
#endif
#ifndef __has_constexpr_builtin
2,
#elif __has_constexpr_builtin(__builtin_exp10l)
1,
#else
0,
#endif
#ifndef __has_builtin
2,
#elif __has_builtin(__builtin_powi)
1,
#else
0,
#endif
#ifndef __has_constexpr_builtin
2,
#elif __has_constexpr_builtin(__builtin_powi)
1,
#else
0,
#endif
#ifndef __has_builtin
2,
#elif __has_builtin(__builtin_powif)
1,
#else
0,
#endif
#ifndef __has_constexpr_builtin
2,
#elif __has_constexpr_builtin(__builtin_powif)
1,
#else
0,
#endif
#ifndef __has_builtin
2,
#elif __has_builtin(__builtin_powil)
1,
#else
0,
#endif
#ifndef __has_constexpr_builtin
2,
#elif __has_constexpr_builtin(__builtin_powil)
1,
#else
0,
#endif
71};
