// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Compare a deferred layout with its sizeof-first control. No code in a
// function depends on the preprocessing mode.
struct Top
{
    volatile int v;
    int plain;
};

struct Container
{
    struct
    {
        volatile int v;
        int plain;
    } part;
};

struct Pointers
{
    union
    {
        int words[4];
        volatile void *volatile slots[2];
    } data;
};

#if COMPLETE
_Static_assert(sizeof(struct Top) == 8, "top");
_Static_assert(sizeof(struct Container) == 8, "nested");
_Static_assert(sizeof(struct Pointers) == 16, "pointers");
#endif

int drop_top(struct Top* p)
{
    int ignored = p->v;
    return 1;
}

int drop_nested(struct Container* p)
{
    int ignored = p->part.v;
    return 1;
}

int drop_link(struct Pointers* p)
{
    volatile void* ignored = p->data.slots[1];
    return 1;
}

int drop_plain(struct Container* p)
{
    int ignored = p->part.plain;
    return 1;
}

int read_pair(struct Container* p)
{
    int x = p->part.v;
    int y = p->part.v;
    return x == y;
}

void write_pair(struct Container* p)
{
    p->part.v = 1;
    p->part.v = 2;
}
