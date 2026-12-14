void f1(int* volatile x) { x[3] = 42; }
int f2(volatile int a) { return a; }
void f3(int x[volatile 5]) { x[3] = 42; }
void f4(int x[const 5]) { x[3] = 42; }
void f5(int x[restrict 5]) { x[3] = 42; }
void f6(int x[static 5]) { x[3] = 42; }
int f7(int x[volatile 5]) { return x[1]; }
