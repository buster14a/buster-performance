// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Linux x86-64. Observe only the current iteration's object.
int main(void)
{
    unsigned long first = 0;
    int errors = 0;
    for (int i = 0; i != 3; ++i)
    {
#if BUSTER_CASE == 1
        int *p = &(static int){ 7 };
#elif BUSTER_CASE == 2
        int *p = (static int[2]){ 7, 0 };
#elif BUSTER_CASE == 3
        struct T { int x; };
        int *p = &(static struct T){ .x = 7 }.x;
#elif BUSTER_CASE == 4
        static int value = 7;
        int *p = &value;
#elif BUSTER_CASE == 5
        static int values[2] = { 7, 0 };
        int *p = values;
#elif BUSTER_CASE == 6
        struct T { int x; };
        static struct T obj = { .x = 7 };
        int *p = &obj.x;
#else
#error Select BUSTER_CASE
#endif
        unsigned long addr = (unsigned long)(void *)p;
        if (!i)
        {
            first = addr;
            if (*p != 7) errors |= 1;
        }
        else
        {
            if (addr != first) errors |= 2;
            if (*p != 7 + i) errors |= 4;
        }
        *p += 1;
    }
    return errors;
}
