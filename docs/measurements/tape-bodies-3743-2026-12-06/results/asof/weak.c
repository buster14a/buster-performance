extern int x;
int g(void) { return &x != 0; }
extern int x __attribute__((weak));
int h(void) { return &x != 0; }
