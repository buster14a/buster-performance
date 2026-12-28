// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Forced roots and references, including one target reachable only by alias.
#include "before.c"
#include "between.c"
#include "after.c"

struct Context { int a, b; };
static int hidden(int x)
{
    return x+17;
}
int through_alias(int) __attribute__((weak,alias("hidden")));

static int kept(int x) __attribute__((used));
static int kept(int x)
{
    return x-9;
}

static int odd(unsigned);
static int even(unsigned n)
{
    return n == 0 || odd(n-1);
}

static int odd(unsigned n)
{
    return n && even(n-1);
}

static int read_context(const struct Context* p) __attribute__((aligned(128)));
static int read_context(const struct Context* p)
{
    static int sequence = 7;
    return sequence++ + p->a + p->b;
}

static int indirect(const struct Context* p)
{
    static int (*const via_data)(const struct Context*) = read_context;
    struct Context { int shadow[2]; };
    struct Context local = {{1,2}};
    return local.shadow[1] + via_data(p);
}

int main(void)
{
    struct Context context = {3,5};
    return !(through_alias(2) == 19 && even(10) && !odd(10) &&
             indirect(&context) == 17 && indirect(&context) == 18);
}
