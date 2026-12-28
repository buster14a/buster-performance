int id(int);
int a(int k) {
  return id(k)+({
    goto x;
    x: k;
  });
x: return k;
}
int b(int k) {
  for(int q[k], i=0; i<k; ++i)
    if(i) q[i]=i; else L: ;
  goto L;
}
int c(int k) {
  if(k) goto MISSING;
  return k;
}
