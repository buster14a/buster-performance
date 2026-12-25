// Every control-flow graph of N blocks with up to two successors each, PART of PARTS of them.
#define main b2_test_main
#include "wf_opt_b2_test.c"
#undef main
int main(int argc, char** argv)
{
    WfOptIrArena scratch;
    B2GraphTally tally;
    memset(&scratch, 0, sizeof(scratch));
    memset(&tally, 0, sizeof(tally));
    uint64_t tried = 0u;
    const bool ok = argc == 4 && wf_opt_ir_arena_init(&scratch, UINT64_C(1) << 20) &&
                    b2g_try_all(&scratch, (uint32_t)atoi(argv[1]), strtoull(argv[2], NULL, 10), strtoull(argv[3], NULL, 10), &tally, &tried);
    printf("%s: %lu graphs of %s blocks, with loops: %u swept, %u only flagged, %u only refused\n", ok ? "same" : "FAIL", (unsigned long)tried, argv[1], tally.swept, tally.flagged, tally.refused);
    return ok ? 0 : 1;
}
