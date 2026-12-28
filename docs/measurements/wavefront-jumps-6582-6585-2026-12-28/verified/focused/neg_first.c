void f(int n) {
  if (n) goto again;
  int (*p)[n];
again: ;
  if (!n) goto again;
}
