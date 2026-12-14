int g(void) { return 0; } int h(void) { return 0; } int f(void) __attribute__((alias("g"), alias("h")));
