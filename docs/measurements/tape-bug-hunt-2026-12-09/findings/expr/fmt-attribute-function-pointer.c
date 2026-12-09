void (*log_fn)(const char *, ...) __attribute__((format(printf, 1, 2)));
void f(long v) { log_fn("%d\n", v); }
