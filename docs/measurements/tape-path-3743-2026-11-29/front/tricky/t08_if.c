#if 1 ? 2 : (1/0)
a
#endif
#if 0 && (1/0) || 1
b
#endif
#if (2 || 1/0) && -1 < 0u == 0 && -1 < 0 && 0x7fffffffffffffff + 0 > 0 && (1 ? -1 : 0u) > 0
c
#endif
#if 'a' == 97 && '\377' < 0 && '\0' == 0 && '\x41' == 'A' && 1 << 3 == 8 && -8 >> 1 == -4 && ~0 == -1 && !0 && 10 % 3 == 1 && -7 / 2 == -3
d
#endif
#if undefined_name || false || true
e
#else
f
#endif
#define ZERO 0
#define ONE 1
#define ADD(a, b) ((a) + (b))
#if ADD(ZERO, ONE) == ONE && defined ZERO && defined(ONE) && !defined NOPE
g
#endif
#if 0
#elif 0
#elif ONE
h
#elif ONE
i
#else
j
#endif
#if 0
# if 1
k
# else
l
# endif
#else
# if 0
m
# elif 1
n
# endif
#endif
#ifdef NOPE
o '
p "
#else /* comment */
q
#endif /* another
comment */
#ifndef NOPE // line comment
r
#endif
#if 0xffffffffffffffff == ~0ull && 1ul << 63 > 0
s
#endif
#if (1 ? 2 : 3) == 2 && (0 ? 2 : 0 ? 3 : 4) == 4 && (1 ? 0 ? 5 : 6 : 7) == 6
t
#endif
