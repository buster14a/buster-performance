__attribute__((always_inline)) inline int a1(int x) { return x + 1; }
int main(void) { return a1(2) - 3; }
