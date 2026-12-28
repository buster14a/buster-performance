int f(int k) {
    {
        int a[k]; L: return a[0];
    }
    {
        int a[k]; if(k) goto L;
    }
}
int g(int k) {
    switch (k) {
    case 1: ;
        typedef int Q[k];
        switch(k) { case 2: k++; }
    default: return k;
    }
}
int h(int n) {
    if (n) goto x;
    int y = missing;
x: return y;
}
