#include <stddef.h>
struct S { char c; int a __attribute__((aligned(16))); int b; };
int main(void) {
    return offsetof(struct S, a) == 16 &&
           offsetof(struct S, b) == offsetof(struct S, a) + sizeof(int) ? 0 : 1;
}
