int puts(const char*); void f(void); void g(void);
int main(void) { f(); g(); return puts("shared") < 0; }
