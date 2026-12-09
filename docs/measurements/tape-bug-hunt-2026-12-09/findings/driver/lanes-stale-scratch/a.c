/* a.c: the longer file, so the lane compiles it first (units go largest first). Its paste and its
   stringification write digits into the front's scratch text. */
#define STR_(x) #x
#define STR(x) STR_(x)
#define CAT_(a, b) a##b
#define CAT(a, b) CAT_(a, b)
int CAT(first_, 1234567) = 1;
const char *where_a = STR(CAT(77777777, 88888888));
