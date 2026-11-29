#define EMPTY
#define SEMI ;
#define STATIC static
#define ALIAS target
#define target(x) [x]
#define K const
int a SEMI STATIC K int b SEMI ALIAS(1) ALIAS EMPTY (2)
#define inline __inline__
inline int f(void);
#undef inline
inline int g(void);
#define const
const int h;
#undef const
const int i;
#define NUM 0x10
#define FL 1.5f
#define STR "s"
#define CH 'c'
NUM FL STR CH NUM+NUM FL-FL STR STR
char*s = "a" "b" /* c */ "d" // e
"f";
int x = 1 +++ 2 --- 3 ->* 4 <<= 5 >>= 6 ... 7 .. 8 . 9;
a+++++b; a-----b; a<<<<b; a>>>>=b; a&&&b; a|||b; a====b; a!==b; a<=>=b; x --> 0; *p++=c; i++==0; a->b->c; a-->b;
0x1p-3 1e+5 1E-5 .5 5. 1.e2 1.5e3f 100ul 077 0 08.5 1ull 1llu 0b101 '\'' '"' "'" "\\" '\\'
a . b a .b a. b a.b a.5 a .5
