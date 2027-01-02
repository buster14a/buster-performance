// From the pinned wf_calls search, reproduce the exact caller for one token.
#define main wf_calls_main
#include "src/tests/compiler/calls.c"
#undef main

int main(int argc, char** argv)
{
    CallsConfig config = CALLS_BASE;
    CallsTape tape;
    Calls* const c = calls_new();
    bool ok = argc == 2 && c && calls_parse_token(argv[1], &config, &tape) && calls_draw(c, config, &tape, 0);
    if (ok)
    {
        ok = printf("%s\n%s\n", calls_prelude, c->caller.text) > 0;
    }
    calls_delete(c);
    return ok ? 0 : 1;
}
