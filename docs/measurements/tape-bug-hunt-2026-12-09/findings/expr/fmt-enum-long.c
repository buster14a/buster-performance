int printf(const char *, ...);
enum EL { AL = 0x100000000L };
void f(enum EL a) { printf("%ld\n", a); }
