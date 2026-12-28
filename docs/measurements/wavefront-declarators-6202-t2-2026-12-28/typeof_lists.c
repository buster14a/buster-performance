int printf(const char*,...); static int c; static int z(void){c+=100;return 0;} static int o(void){c+=1;return 3;}
#define T(n, ...) { c=0; __VA_ARGS__; printf(n " %d\n",c); }
int main(void){int n=3;int a[2][n]; long v;
T("A", typedef __typeof__(a[z()]) R, *Q, X[2])
T("B", typedef __typeof__(int[o()]) R, *Q, X[2])
T("C", __typeof__(*(int (*)[o()])a) x, *y, w[2])
T("D", __typeof__(__typeof__(a[z()])) x, *y, w[2])
T("E", __typeof__(__typeof__(int[o()]) *) x, *y, w[2])
T("I", for (__typeof__(a[z()]) *i = 0, *j = 0; i;) )
T("K", __auto_type i = a + z())
T("L", const __typeof__(a[z()]) *i = 0, *j = 0; __typeof__(c++) k, l)
T("M", v = ({ __typeof__(a[z()]) *i = 0, *j = 0; 1; }))
return 0;}
