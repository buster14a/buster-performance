void f(int n) {
  {
    int a[n];
    if (n) goto again;
  again: ;
  }
  goto again;
}
