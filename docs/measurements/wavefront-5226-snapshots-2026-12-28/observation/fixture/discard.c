// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// An unreachable definition with an error in the pinned compiler. Its name
// also occurs in the body of an unrelated function as a local variable.
#include "before.c"
#include "between.c"
#include "after.c"
static int hidden_error(int x)
{
    return x + absent_declaration;
}
static int bridge(int x)
{
    int hidden_error = x + 1;
    return hidden_error;
}
int main(void)
{
    return bridge(41) != 42;
}
