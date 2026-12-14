#include <stdio.h>
#include <stddef.h>
static volatile unsigned calls;
int observed_cmp(const void *a,const void *b,size_t n) {calls++;return (a==b && n==17)?7:0;}
#ifndef RENAMED
int memcmp(const void *a,const void *b,size_t n) {return observed_cmp(a,b,n);}
#endif
extern int check_route(const void *,const void *);
int main(void) {char a[17]={0},b[17]={0}; int x=check_route(a,a),y=check_route(a,b); if (x||!y||calls!=2) return 2; puts("2 observed calls");return 0;}
