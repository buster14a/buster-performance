#define STR(x) #x
#define TWO(a, b) a b
int a0; \
  /* a comment after a splice */ int a1;
   \
#define A 3
int a2 = A;
/* c */ \
#define B 4
int b = B;
const char* s = TWO(STR(k), \
  STR(m));
/* x */ /* y
z */ \
   /* w */ #define C 5
int c = C;
int d /* not fresh */ ; // tail
	#	define	D	6
int e = D;
