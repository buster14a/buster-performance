typedef const void *cvp;
int f(int cond) { int arr[2]; int *p = arr; return (char *)((cond ? p : (const cvp)false) + 1) - (char *)arr; }
