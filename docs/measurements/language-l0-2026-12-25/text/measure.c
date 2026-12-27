#include "text.h"
#include "files.h"
#include "../control/count.h"

static unsigned pass(TNames* names, Tokens* t, Source* input, unsigned files)
{
    check(t_init(names), "init");
    unsigned total = 0;
    for (unsigned j = 0; j < files; ++j)
    {
        Source src = input[j];
        check(t_scan(names, t, src.bytes, src.length), src.path);
        total += t->count;
    }
    return total;
}
int main(int argc, char** argv)
{
    check(argc > 5, "variant pad condition round sources...");
    unsigned count = argc - 5;
    Source* input = calloc(count, sizeof(*input));
    check(input != NULL, "inputs");
    for (unsigned i = 0; i < count; ++i)
    {
        input[i] = load(argv[i + 5]);
    }
    Tokens t = {0};
    TNames names = {0};
    if (!strcmp(argv[3], "light"))
    {
        light_work(150);
    }
    else if (!strcmp(argv[3], "steady"))
    {
        uint64_t until = nanos() + 150000000;
        do
        {
            check(pass(&names, &t, input, count) == 2265184, "warm-up tokens");
            t_release(&names);
            t_free(&t);
        } while (nanos() < until);
    }
    else
    {
        check(!strcmp(argv[3], "fresh"), "unknown condition");
    }
    Meter m;
    open_group(&m);
    begin_group(&m);
    unsigned total = pass(&names, &t, input, count);
    end_group(&m);
    check(total == 2265184 && names.count - T_LIMIT == 47541, "token or spelling count");
    print_group(argv[1], argv[2], argv[3], argv[4], total, &m);
    t_release(&names);
    t_free(&t);
    for (unsigned i = 0; i < count; ++i)
    {
        free(input[i].bytes);
    }
    free(input);
    return 0;
}
