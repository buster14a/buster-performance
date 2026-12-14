#define D(a) a##0, a##1, a##2, a##3, a##4, a##5, a##6, a##7, a##8, a##9,
#define C(a) D(a##0) D(a##1) D(a##2) D(a##3) D(a##4) D(a##5) D(a##6) D(a##7) D(a##8) D(a##9)
#define B(a) C(a##0) C(a##1) C(a##2) C(a##3) C(a##4) C(a##5) C(a##6) C(a##7) C(a##8) C(a##9)
#define A(a) B(a##0) B(a##1) B(a##2) B(a##3) B(a##4) B(a##5) B(a##6) B(a##7) B(a##8) B(a##9)
long run(long x)
{
    int t[] = { A(1) A(2) A(3) A(4) };
    return t[x] + (long)(sizeof(t) / sizeof(t[0]));
}
