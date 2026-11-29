#define L __LINE__
#define F(x) x __LINE__ L
#define G(x) F(x) __LINE__
__LINE__ L
F(a)
F(
b
)
F(__LINE__
) G(c
__LINE__
) x
#line 100
__LINE__ L
#line 200 "other.c"
__LINE__ __FILE__ L
#define FL __FILE__
FL
#if __LINE__ == 206 && \
    __LINE__ == 206
yes
#else
no __LINE__
#endif
__LINE__ \
__LINE__ \
  L
#define H() __LINE__
H(
\
)
H \
() __COUNTER__ __COUNTER__ __INCLUDE_LEVEL__
