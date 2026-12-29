#define P(x) ((x)+9)
#define KEY P
#if 0
#error A
#elifdef P
#define HIT 1
#elifndef UNKNOWN
#error B
#else
#error C
#endif
#if 0
#error D
#elifndef KEY
#error E
#elifdef/**/KEY
#define HIT2 1
#endif
#if 0
#error F
%:elifndef NOT_YET
#define HIT3 1
#endif
#if !HIT || !HIT2 || !HIT3
#error wrong selection
#endif
int f(void) { return 1; }
