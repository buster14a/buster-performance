# inst.py TREE: timestamps in the merge of TREE's foreign_literals.c, which is the working tree's
import shutil,sys
S='/home/user/buster/src/buster/compiler/'; T=sys.argv[1]+'/src/buster/compiler/'
for f in ('foreign_literals.c','foreign_constants.c','foreign_gc_link.c','buster_ld_merged.c','buster_ld_daemon.c','foreign_driver.c'): shutil.copy(S+f,T+f)
if len(sys.argv)>2: sys.exit()
p=T+'foreign_literals.c'; t=open(p).read()
def sub(a,b,n=1):
    global t
    assert t.count(a)==n,(t.count(a),a[:110]); t=t.replace(a,b)
sub("// The most bytes that a section's strings take of a pool that isn't the kernel's","""#include <time.h>
static double lt_at; static char lt_line[2000]; static int lt_n;
static void lt(const char* name) { if (lane_index() == 0) { struct timespec s; clock_gettime(CLOCK_MONOTONIC, &s); const double now = (double)s.tv_sec * 1e6 + (double)s.tv_nsec / 1e3; if (name) { lt_n += snprintf(lt_line + lt_n, sizeof(lt_line) - (size_t)lt_n, " %s=%.0f", name, now - lt_at); } lt_at = now; } }
// The most bytes that a section's strings take of a pool that isn't the kernel's""")
sub("    foreign_literals_select(literals, mine, first.arena);\n    bool more = foreign_literals_proceed(literals);\n","    lt(0);\n    foreign_literals_select(literals, mine, first.arena);\n    bool more = foreign_literals_proceed(literals);\n    lt(\"select\");\n")
sub("    // The kernel takes both of a thread's arenas.\n","    lt(\"plan\");\n    // The kernel takes both of a thread's arenas.\n")
sub("    more = more && foreign_literals_entries(literals);\n","    lt(\"strings\");\n    more = more && foreign_literals_entries(literals);\n    lt(\"close\");\n")
sub("        lane_sync();\n        for (uint32_t pass = FOREIGN_CONSTANTS_FIND;","        lane_sync();\n        lt(\"clear\");\n        for (uint32_t pass = FOREIGN_CONSTANTS_FIND;")
sub("            more = foreign_literals_proceed(literals);\n            if (more && pass == FOREIGN_CONSTANTS_COUNT)\n","            more = foreign_literals_proceed(literals);\n            lt(pass == FOREIGN_CONSTANTS_FIND ? \"find\" : pass == FOREIGN_CONSTANTS_COUNT ? \"count\" : pass == FOREIGN_CONSTANTS_COPY ? \"copy\" : \"places\");\n            if (more && pass == FOREIGN_CONSTANTS_COUNT)\n")
sub("        foreign_literals_symbols(literals, mine, sections.arena, odd.arena);\n        lane_sync();\n","        lt(\"map\");\n        foreign_literals_symbols(literals, mine, sections.arena, odd.arena);\n        lane_sync();\n        lt(\"symbols\");\n")
sub("        foreign_literals_fixups(literals, mine, odd.arena);\n","        foreign_literals_fixups(literals, mine, odd.arena);\n        lt(\"fixups\");\n")
sub("            uint32_t odd_count = 0;\n","            lt(\"meanings\");\n            uint32_t odd_count = 0;\n")
sub("                foreign_literals_commit(literals);\n            }\n","                foreign_literals_commit(literals);\n            }\n            lt(\"commit\"); fprintf(stderr, \"LT odd=%u%s\\n\", odd_count, lt_line);\n")
sub("        lt(\"clear\");\n","        lt(\"clear\");\n        { volatile uint8_t sink = 0; for (uint32_t s = begin; s < literals->section_count; s += 1) { for (uint64_t at = 0; at < literals->sections[s].size; at += 64) { sink = (uint8_t)(sink + literals->sections[s].bytes[at]); } } }\n        lane_sync();\n        lt(\"touch\");\n")
open(p,'w').write(t)
