void *unreachable(void) { static void* volatile t = &&dead; return t; dead: return 0; }
int tls(void) { static _Thread_local void *t = &&a; goto *t; a: return 3; }
int offset(void) { static void *t = &&a + 5; goto *(t - 5); a: return 5; }
int diff(void) { static long d = &&a - &&b; goto *(&&b + d); a: return 6; b: return 10; }
int fine(int n){static void *p[] = {&&a,&&b}; goto *p[n]; a: return 12; b: return 23;}
int main(void) { return !unreachable() || tls()!=3 || offset()!=5 || diff()!=6 || fine(1)!=23; }
