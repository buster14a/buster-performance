#define C(...) __VA_OPT__(,) ## __VA_ARGS__
int a[] = { 1 C(2) };
#define DUP(...) __VA_ARGS__ ## __VA_ARGS__
int b[] = { DUP(7,) };
#define OMIT(h, ...) h __VA_OPT__(,) ## __VA_ARGS__
int c[] = { OMIT(5), OMIT(6,), OMIT(7,8) };
