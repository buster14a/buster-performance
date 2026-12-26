#include <stdio.h>
#include <stdint.h>
static int *gp;
static int table[257];
struct pair { int x,y; };
static __attribute__((noinline)) int set(int *p,int n){ *p=n;return *p; }
static __attribute__((noinline)) int reset(int **pp, int n) { *pp = table+n; return n; }
static __attribute__((noinline)) int keep(int *x,int n){ gp=x;return n; }
static __attribute__((noinline)) int pick(int n) {
    int s = 0;
    { int x=n; s += set(&x, n+1); s += x; }
    { int x=n*3; for(int j=0;j<(n&7);j++) x+=2*j; s+=x; }
    { int x=n; { int y=set(&((x)), n+3); s+=y;} s+=x; }
    { int x=n,y=1; s+=set((int*)(void*)&(x), n+4); s+=x+y; }
    { int x=n; s+=set((&(x))+0, n+6); s+=x; }
    { int x=n; s+=set((&((x)))+0, n+7); s+=x; }
    { int x=n; s+=set(&(&(x))[0], n+8); s+=x; }
    { int x=n; s+=set(&(((&(x))))[0], n+9); s+=x; }
    { int x=n; s+=set(&(((((((((((((((((((((x))))))))))))))))))))), n+10); s+=x; }
    { int x = keep(&x,n+1); s+=x; *gp=n+11; s+=x; gp=0; }
    { int x = {n}; int *p = &x; *p = n+12; s+=x; }
    { int x=n; s+=set(&(_Generic(0, int: x)), n+13); s+=x; }
    { int x=n; s+=set(&_Generic(0, int: x), n+14); s+=x; }
    { int x=n; int y=({set(&x, n+15); x;}); s+=y+x; }
    { int x=n; { int x = 2*n; s+=x; } s+=set(&x, n+16);s+=x; }
    { int x=n; { int x = n; s+=set(&x,n+17);s+=x; } s+=x; }
    { int x=n; for (int j=0;j<3;j++){ int x=j; s+=set(&x, n+j); s+=x; } s+=x; }
    for (int x=n; x<=n+2; x++) s+=set(&x,x);
    { volatile int x=n; x+=1;s+=x; }
    { _Atomic int x=n; s+=x; }
    { int *p=table; reset(&p,n); s+=*p; }
    { int *p=table+n; s+=set(&p[0],n+1); s+=*p; }
    { int *p=table; s+=set(&((p))[n],n+2); s+=*(p+n); }
    { int *p=table; s+=set(&((p)[n]),n+3); s+=p[n]; }
    { int *p=table; s+=reset(&((p)),n);s+=p[0]; }
    { int *p=table; s+=reset(&(&p)[0],n);s+=p[0]; }
    { struct pair q={n,n+1};struct pair *p=&q;s+=set(&((p))->x,n+12); s+=q.x; }
    { int x[2]={n,n+1};s+=set(&x[1],n+13);s+=x[1]; }
    { int x=4; int y=(x & n); s+= x+y; }
    { int x=n; for (int i=0;i<100;++i){ if(i&1){x^=i;} else {x+=i;}} s+=x; }
    return s;
}
static __attribute__((noinline)) int long_block(int n) {
    int s=0;
    { int x=n; s+=x; }
    { int x=n;
#define BIG1 s+=x&1;
#define BIG2 BIG1 BIG1 BIG1 BIG1 BIG1 BIG1 BIG1 BIG1 BIG1 BIG1
#define BIG3 BIG2 BIG2 BIG2 BIG2 BIG2 BIG2 BIG2 BIG2 BIG2 BIG2
    BIG3 BIG3 BIG3
    set(&x,n+151);s+=x; }
    return s;
}
int main(void){for(int i=0;i<256;i++){int g=pick(i);printf("%d %d %d\n",i,g,long_block(i));}return 0;}
