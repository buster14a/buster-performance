#include <stdio.h>
#define STR(x) #x
int main(void) { puts(STR("a\
b"'c'"d")); puts(STR(1+\
2+'x')); }
