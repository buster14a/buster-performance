#!/usr/bin/env python3
# clockpatch.py SRC_DIR HARNESS: finer section clocks for a measuring build of the front (BUSTER_FRONT_CLOCK): the
# directive's name, a #define's simple reading, its line's lexing, its building (by which reading gave the tokens),
# its adding, and the segment loop; how often each section is entered; what a reading of the clock costs.
import sys
src, harness = sys.argv[1], sys.argv[2]
p = src + '/buster/compiler/c_tape_front.c'
s = open(p).read()
def sub(old, new, count=1):
    global s
    assert s.count(old) == count, (old, s.count(old))
    s = s.replace(old, new)
sub('#define BUSTER_FRONT_CLOCK_COUNT 9u\n', '''#define BUSTER_FRONT_CLOCK_DEFINE_SIMPLE 9u
#define BUSTER_FRONT_CLOCK_DEFINE_LINE 10u
#define BUSTER_FRONT_CLOCK_BUILD_SIMPLE 11u
#define BUSTER_FRONT_CLOCK_BUILD_LINE 12u
#define BUSTER_FRONT_CLOCK_DEFINE_ADD 13u
#define BUSTER_FRONT_CLOCK_NAME 14u
#define BUSTER_FRONT_CLOCK_SEGMENT 15u
#define BUSTER_FRONT_CLOCK_IFDEF 16u
#define BUSTER_FRONT_CLOCK_ENDIF 17u
#define BUSTER_FRONT_CLOCK_ELSE 18u
#define BUSTER_FRONT_CLOCK_UNDEF 19u
#define BUSTER_FRONT_CLOCK_COUNT 20u
''')
sub('static uint32_t front_clock_current;\n', 'static uint32_t front_clock_current;\nstatic uint64_t front_clock_enters[BUSTER_FRONT_CLOCK_COUNT];\n')
sub('    front_clock_current = activity;\n    return before;\n', '    front_clock_current = activity;\n    front_clock_enters[activity] += 1;\n    return before;\n')
sub('''    const FrontDirective directive = front_directive_name(at, &after);
    const uint32_t clock = front_clock(directive == FRONT_DIRECTIVE_DEFINE ? BUSTER_FRONT_CLOCK_DEFINE : directive == FRONT_DIRECTIVE_INCLUDE || directive == FRONT_DIRECTIVE_INCLUDE_NEXT ? BUSTER_FRONT_CLOCK_INCLUDE : BUSTER_FRONT_CLOCK_DIRECTIVE);
''', '''    const uint32_t clock = front_clock(BUSTER_FRONT_CLOCK_NAME);
    const FrontDirective directive = front_directive_name(at, &after);
    (void)front_clock(directive == FRONT_DIRECTIVE_DEFINE ? BUSTER_FRONT_CLOCK_DEFINE : directive == FRONT_DIRECTIVE_INCLUDE || directive == FRONT_DIRECTIVE_INCLUDE_NEXT ? BUSTER_FRONT_CLOCK_INCLUDE :
                      directive == FRONT_DIRECTIVE_IFDEF || directive == FRONT_DIRECTIVE_IFNDEF ? BUSTER_FRONT_CLOCK_IFDEF : directive == FRONT_DIRECTIVE_ENDIF ? BUSTER_FRONT_CLOCK_ENDIF :
                      directive == FRONT_DIRECTIVE_ELSE || directive == FRONT_DIRECTIVE_ELIF ? BUSTER_FRONT_CLOCK_ELSE : directive == FRONT_DIRECTIVE_UNDEF ? BUSTER_FRONT_CLOCK_UNDEF : BUSTER_FRONT_CLOCK_DIRECTIVE);
''')
sub('''            else if (front_define_simple(F, cursor) || (front_lex_line(F, &F->line, cursor) == FRONT_STOP_LINE && front_line_tokens(F, &F->line)))
            {
                front_define(F);
            }
''', '''            else
            {
                (void)front_clock(BUSTER_FRONT_CLOCK_DEFINE_SIMPLE);
                const bool simple = front_define_simple(F, cursor);
                bool got = simple;
                if (!simple)
                {
                    (void)front_clock(BUSTER_FRONT_CLOCK_DEFINE_LINE);
                    got = front_lex_line(F, &F->line, cursor) == FRONT_STOP_LINE && front_line_tokens(F, &F->line);
                }
                (void)front_clock(simple ? BUSTER_FRONT_CLOCK_BUILD_SIMPLE : BUSTER_FRONT_CLOCK_BUILD_LINE);
                if (got)
                {
                    front_define(F);
                }
                (void)front_clock(BUSTER_FRONT_CLOCK_DEFINE);
            }
''')
sub('''    if (add && front_reserve(F, &F->parameter_ids, &F->parameter_capacity, F->parameter_count, (uint64_t)F->parameter_count + parameter_count, 4, 0))
    {
        memcpy(F->parameter_ids + F->parameter_count, parameter_ids, (uint64_t)parameter_count * 4u);
''', '''    (void)front_clock(BUSTER_FRONT_CLOCK_DEFINE_ADD);
    if (add && front_reserve(F, &F->parameter_ids, &F->parameter_capacity, F->parameter_count, (uint64_t)F->parameter_count + parameter_count, 4, 0))
    {
        memcpy(F->parameter_ids + F->parameter_count, parameter_ids, (uint64_t)parameter_count * 4u);
''')
sub('''    bool more = false;
    bool looking = true;
    while (looking && !F->bailed && !F->unit_done)
    {
        if (F->pending == FRONT_STOP_DIRECTIVE)
''', '''    bool more = false;
    bool looking = true;
    const uint32_t segment_clock = front_clock(BUSTER_FRONT_CLOCK_SEGMENT);
    while (looking && !F->bailed && !F->unit_done)
    {
        if (F->pending == FRONT_STOP_DIRECTIVE)
''')
sub('''            }
        }
    }
    return more;
}

static bool front_cache_reserve(''', '''            }
        }
    }
    (void)front_clock(segment_clock);
    return more;
}

static bool front_cache_reserve(''')
open(p, 'w').write(s)
h = open(harness).read()
old = '''        static const char* const names[BUSTER_FRONT_CLOCK_COUNT] = { "other", "lex", "resolve", "engine", "define", "condition", "skip", "include", "directive" };'''
assert h.count(old) == 1
h = h.replace(old, '''        static const char* const names[BUSTER_FRONT_CLOCK_COUNT] = { "other", "lex", "resolve", "engine", "define", "condition", "skip", "include", "directive", "define-simple", "define-line", "build-simple", "build-line", "define-add", "name", "segment", "ifdef", "endif", "else", "undef" };''')
old = '''        fputc('\\n', stderr);
    }'''
assert h.count(old) >= 1
i = h.index(old, h.index('static const char* const names[BUSTER_FRONT_CLOCK_COUNT]'))
h = h[:i] + '''        fputc('\\n', stderr);
        fprintf(stderr, "enters (a compile):");
        for (uint32_t i = 0; i < BUSTER_FRONT_CLOCK_COUNT; i += 1) { fprintf(stderr, " %s %llu", names[i], (unsigned long long)(front_clock_enters[i] / repeat)); }
        fputc('\\n', stderr);
        const uint64_t t0 = __rdtsc();
        for (uint32_t i = 0; i < (UINT32_C(1) << 20); i += 1) { (void)front_clock(BUSTER_FRONT_CLOCK_LEX); (void)front_clock(BUSTER_FRONT_CLOCK_OTHER); }
        fprintf(stderr, "a reading of the clock: %.1f ticks\\n", (double)(__rdtsc() - t0) / (double)(UINT32_C(2) << 20));
    }''' + h[i + len(old):]
open(harness, 'w').write(h)
