int f(int k, int n) {
 void *p = &&L;
 L: k--;
 { int a[n]; if(k) goto *p;
   L: k++; }
 return k;
}
