// Positive C23 typeof and typeof_unqual controls.
// Compile one case with -DBUSTER_CASE=N for N in 1..16.

#if BUSTER_CASE == 1
// Type-name form preserves a scalar type.
int main(void)
{
    typeof(unsigned long) x = 0;
    return _Generic(&x, unsigned long *: 0, long *: 1, default: 2);
}
#endif

#if BUSTER_CASE == 2
// Type-name form keeps a const pointee and volatile pointer.
int main(void)
{
    typeof(const int * volatile) p = 0;
    return _Generic(&p,
                    const int * volatile *: 0,
                    const int **: 1,
                    int * volatile *: 2,
                    default: 3);
}
#endif

#if BUSTER_CASE == 3
// Type-name form preserves an array bound.
int main(void)
{
    typeof(int[4]) a;
    return _Generic(&a, int (*)[4]: 0, int (*)[5]: 1, int **: 2, default: 3);
}
#endif

#if BUSTER_CASE == 4
// Type-name form preserves a function pointer signature.
int main(void)
{
    typeof(int (*)(int, long)) fp = 0;
    return _Generic(fp,
                    int (*)(int, long): 0,
                    int (*)(long, int): 1,
                    int (*)(int): 2,
                    default: 3);
}
#endif

#if BUSTER_CASE == 5
// Expression form keeps a top-level const qualifier.
int main(void)
{
    const int ci = 0;
    typeof(ci) x = 0;
    return _Generic(&x, const int *: 0, int *: 1, default: 2);
}
#endif

#if BUSTER_CASE == 6
// Expression form keeps a top-level volatile qualifier.
int main(void)
{
    volatile int vi = 0;
    typeof(vi) x = 0;
    return _Generic(&x, volatile int *: 0, int *: 1, default: 2);
}
#endif

#if BUSTER_CASE == 7
// Expression form keeps an _Atomic qualifier.
int main(void)
{
    _Atomic int ai = 0;
    typeof(ai) x = 0;
    return _Generic(&x, _Atomic int *: 0, int *: 1, default: 2);
}
#endif

#if BUSTER_CASE == 8
// Expression form preserves array type and bound without decay.
int main(void)
{
    int a[6] = { 0 };
    typeof(a) b;
    return _Generic(&b, int (*)[6]: 0, int (*)[5]: 1, int **: 2, default: 3);
}
#endif

#if BUSTER_CASE == 9
// Expression form preserves function type without decay.
static int bump(int x)
{
    return x + 1;
}

int main(void)
{
    (void)bump;
    return _Generic((typeof(bump) *)0, int (*)(int): 0, int (**)(int): 1, default: 2);
}
#endif

#if BUSTER_CASE == 10
// Type-name unqual strips const and volatile.
int main(void)
{
    typeof_unqual(const volatile long) x = 0;
    return _Generic(&x,
                    long *: 0,
                    const long *: 1,
                    volatile long *: 2,
                    const volatile long *: 3,
                    default: 4);
}
#endif

#if BUSTER_CASE == 11
// Type-name unqual strips an _Atomic qualifier.
int main(void)
{
    typeof_unqual(_Atomic int) x = 0;
    return _Generic(&x, int *: 0, _Atomic int *: 1, default: 2);
}
#endif

#if BUSTER_CASE == 12
// Expression unqual strips a top-level const.
int main(void)
{
    const int ci = 0;
    typeof_unqual(ci) x = 0;
    return _Generic(&x, int *: 0, const int *: 1, default: 2);
}
#endif

#if BUSTER_CASE == 13
// Expression unqual strips a top-level volatile.
int main(void)
{
    volatile int vi = 0;
    typeof_unqual(vi) x = 0;
    return _Generic(&x, int *: 0, volatile int *: 1, default: 2);
}
#endif

#if BUSTER_CASE == 14
// Expression unqual strips an _Atomic qualifier.
int main(void)
{
    _Atomic int ai = 0;
    typeof_unqual(ai) x = 0;
    return _Generic(&x, int *: 0, _Atomic int *: 1, default: 2);
}
#endif

#if BUSTER_CASE == 15
// Unqual strips the pointer qualifier but keeps const on the pointee.
int main(void)
{
    const int * volatile p = 0;
    typeof_unqual(p) q = 0;
    return _Generic(&q,
                    const int **: 0,
                    const int * volatile *: 1,
                    int **: 2,
                    default: 3);
}
#endif

#if BUSTER_CASE == 16
// Address-of generic selection picks the exact qualified pointer type.
int main(void)
{
    const int * volatile p = 0;
    typeof(p) kept = 0;
    return _Generic(&kept,
                    const int * volatile *: 0,
                    const int **: 1,
                    int * volatile *: 2,
                    int **: 3,
                    default: 4);
}
#endif
