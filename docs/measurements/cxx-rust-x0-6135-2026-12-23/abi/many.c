// buster#6135, X0.4: one object with more than 65,280 sections and more than 65,536 symbols. usage: many OUT.o COUNT
// COUNT inline functions, each in a COMDAT group of its own with an unwind record: many_N() returns N. many_sum() calls
// every thousandth of them.
#define BUSTER_WF_X0_CASES 1
#include "buster/compiler/c_wavefront.c"
#include "object.h"

static void name_of(char* text, uint32_t i)
{
    char base[32];
    const int n = snprintf(base, sizeof(base), "many_%u", i);
    snprintf(text, 48, "_Z%d%sv", n, base);
}

int main(int argc, char** argv)
{
    int result = 2;
    if (argc == 3)
    {
        const uint32_t count = (uint32_t)atoi(argv[2]);
        char name[48];
        ob_init(4u * count + 64u, 4u * count + 64u);
        for (uint32_t i = 0; i < count; i += 1)
        {
            name_of(name, i);
            begin(name, true, 0);
            movi(RAX, (int32_t)i);
            leave();
            end();
            if (i % 1000u == 999u)
            {
                ob_take();
            }
        }
        ob_take();
        begin("_Z8many_sumv", false, 16);
        movi(RAX, 0);
        store(RBP, -8, RAX);
        for (uint32_t i = 0; i < count; i += 1000)
        {
            name_of(name, i);
            call(name);
            add(RAX, RAX);
            load(RCX, RBP, -8);
            add(RCX, RAX);
            store(RBP, -8, RCX);
        }
        load(RAX, RBP, -8);
        leave();
        end();
        ob_finish(argv[1]);
        result = 0;
    }
    return result;
}
