int printf(const char *, ...);
#define STR_(x) #x
#define STR(x) STR_(x)
#define CAT_(a, b) a##b
#define CAT(a, b) CAT_(a, b)
int CAT(unique_, __LINE__) = 1;
extern int unique_6;
int main(void) { printf("%s %d\n", "b.c:" STR(__LINE__), unique_6); return 0; }
