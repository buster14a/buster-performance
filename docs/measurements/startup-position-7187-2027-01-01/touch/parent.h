// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Included immediately before launch() in the offline reader.
static int prime;
static int parent_change;
static int reads[2][3];

static void observe_parent(Record* r)
{
    read_line(r);
    int before;
    int after;
    int off;
    int byte;
    char symbol[12];
    check(sscanf(r->line, "PARENT %11s offset=%4d byte=%3d before=%7d after=%7d",
                 symbol, &off, &byte, &before, &after) == 5 && before > 0 && after >= before, "parent read");
    // libc.so on this host. Both entries start with endbr64 (f3 0f 1e fa).
    match(r, "PARENT %s offset=%d byte=243 before=%d after=%d\n",
          prime ? "execve" : "addopen", prime ? 0xe00 : 0xbb0, before, after);
    parent_change = after - before;
    reads[prime][parent_change < 2 ? parent_change : 2] += 1;
}
