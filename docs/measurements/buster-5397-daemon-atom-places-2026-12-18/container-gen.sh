# gen.sh NAME VARIANT -> writes NAME.c for variant 0/1
name=$1; v=$2
case $name in
tls) cat > tls.c <<C
#include <stdio.h>
__thread int t = 5;
static __thread int u;
static const char msg[] = "v=$v";
int main(void) { t++; u += 2; printf("%s %d %d\n", msg, t, u); return 0; }
C
;;
min) cat > min.c <<C
int main(void) { volatile int x = 3$v; return x - 3$v; }
C
;;
big) cat > big.c <<C
#include <stdio.h>
#include <stdlib.h>
static const char tag[] = "tag$v";
int counter = 7;
int* ptr = &counter;
static void bye(void) { printf("bye %d\n", *ptr); }
__attribute__((destructor)) static void d1(void) { printf("d1 %s\n", tag); }
__attribute__((constructor)) static void c1(void) { counter += 1; }
const char* names[] = { "a", "b", tag };
int main(void) { atexit(bye); printf("%s %s %d\n", tag, names[2], counter); return 0; }
C
;;
esac
