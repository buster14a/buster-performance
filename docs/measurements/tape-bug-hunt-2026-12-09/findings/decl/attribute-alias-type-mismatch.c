int g(void) { return 0; } long f(int) __attribute__((alias("g")));
