static int helper(int x) { return x * 3 + 1; }
__attribute__((noinline)) static int helper2(int x) { return helper(x) ^ 7; }
static const char msg[] = "hello";
static int counter;
extern int ext(int);
int api(int x) { counter += helper2(x); return ext(counter) + msg[x & 3]; }
