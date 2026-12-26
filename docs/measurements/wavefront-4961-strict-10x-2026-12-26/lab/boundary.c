// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include <stdio.h>
int main(void)
{
    for (int i = 0; i < 16376; ++i)
    {
        puts("int tentative;");
    }
    puts("static int g(int n) { return n; }");
    printf("int (*factory(k))(int) char k;%128s{ return k ? g : 0; }\n", "");
    puts("int use(void) { return factory(1)(42); }");
    return 0;
}
