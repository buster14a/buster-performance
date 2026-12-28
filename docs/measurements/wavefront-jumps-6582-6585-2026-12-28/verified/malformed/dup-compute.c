int f(int k, int n) {
 void *p = &&L;
 { int a[n]; if(k) goto *p;
   L: k++; }
 L: return k;
}
