// buster#6135, X0.5: with -DTRACE=1, the ranges of the tapes in the order they are read or written, for budget/revisits.c.
// A row is four 32-bit numbers: the pass, the tape (0: the text's, in tokens; 1: typed entries; 2: members' types), the first
// and the end. Without it, nothing.
#if TRACE
static FILE* trace_file;
static u32 trace_from;
static u32 trace_pass;
static u32 p;

static void trace_range(u32 tape, u32 from, u32 to)
{
    const u32 row[4] = { trace_pass, tape, from, to };
    if (trace_file != NULL && to > from)
    {
        fwrite(row, sizeof(row), 1, trace_file);
    }
}
#define TRACE_RANGE(tape, from, to) trace_range(tape, from, to)

// Tokens of the expressions inside the types of a class's members, read again: array bounds, decltype, constant arguments.
// Copying a member's type leaves the work for them out.
static u32 inside_types;
static u32 inside_depth;
#define INSIDE_BEGIN() (inside_depth += 1u)
#define INSIDE_END(from) (inside_depth -= 1u, inside_types += rereading && block == 0 && inside_depth == 0 ? done + 1u - (from) : 0u)
#define TRACE_PASS(pass) (trace_range(0, trace_from, p + 1u), trace_from = p, trace_pass = (pass), count_calls())

// Calls read in a pass: settled, waiting, and the settled calls, operators and conversions whose overload has to be chosen.
static void count_calls(void)
{
    static u32 before[3];
    printf("calls\t%u\t%u\t%u\t%u\n", trace_pass, calls_read[0] - before[0], calls_read[1] - before[1], chosen - before[2]);
    before[0] = calls_read[0];
    before[1] = calls_read[1];
    before[2] = chosen;
}
#else
#define TRACE_RANGE(tape, from, to) ((void)0)
#define TRACE_PASS(pass) ((void)0)
#define INSIDE_BEGIN() ((void)0)
#define INSIDE_END(from) ((void)0)
#endif
