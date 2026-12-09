#include <cstdio>
extern "C" void cframe(void);
extern "C" void thrower(void){ throw 1; }
int main(){ try { cframe(); } catch (int) { printf("caught\n"); } return 0; }
