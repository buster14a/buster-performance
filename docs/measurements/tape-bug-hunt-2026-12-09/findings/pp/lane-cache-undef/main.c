int printf(const char *, ...);
const char *a(void), *b(void);
int main(void) { printf("a=%s b=%s\n", a(), b()); return 0; }
