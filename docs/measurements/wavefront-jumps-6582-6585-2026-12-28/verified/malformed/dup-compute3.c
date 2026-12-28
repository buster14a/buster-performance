int f(int k, int n) {
 void *p = &&L;
 { int a[n]; L: k++; if(k) goto *p; }
 L: return k;
}
