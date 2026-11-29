/* a comment */ #define A 1
/* a comment
   of two lines */ #define B 2
int a = A; int b = B;
/* one */ /* two */   #  define D 4
int d = D;
#if 0
/* skipped */ #else
int e1;
/* skipped, fresh */ #endif
#if 0
x = "str"; /* then a comment with a directive inside
#endif
*/
// a line comment /* that opens nothing
'"' /* quote in a char constant, then a comment
#endif
*/
"/*" not_a_comment
int f0; /* a comment
*/ #endif
#else
int e2 = "/*"[0]; // /* nothing
int e3 = '"'; /* " */ int e4 = '\''; /* ' */
#endif
#define STR(x) \
   #x
const char* s = STR(q r);
int tail; /* multi
line */ int after_comment;
#define E(x) x
int g = E(1 /* c */ + /* d
*/ 2);
