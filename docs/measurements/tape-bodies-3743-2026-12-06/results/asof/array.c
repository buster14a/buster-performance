extern int a[];
int g(int i) { return a[i]; }
int a[10];
int h(void) { return sizeof(a) / sizeof(a[0]); }
