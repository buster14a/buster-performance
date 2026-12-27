#!/usr/bin/env python3
"""Instrument a disposable source tree. Build separate whole and split profiles."""
import pathlib
import sys

tree, mode = pathlib.Path(sys.argv[1]), sys.argv[2]
assert mode in ("whole", "split")
path = tree / "src/buster/compiler/opt/gang.c"
s = path.read_text()
assert "s2_stamp" not in s
probes = r"""
static inline uint64_t s2_stamp(void)
{
    _mm_lfence();
    const uint64_t t = __rdtsc();
    _mm_lfence();
    return t;
}
static uint64_t s2_order, s2_masks, s2_edges, s2_count;
"""
def insert(old, new):
    global s
    assert s.count(old) == 1, old
    s = s.replace(old, new)
insert("#pragma once", "#pragma once\n" + probes)
insert("WfGang g = {", """s2_order = s2_masks = s2_edges = s2_count = 0u;
    const uint64_t empty0 = s2_stamp();
    const uint64_t empty1 = s2_stamp();
    const uint64_t begin = s2_stamp();
    WfGang g = {""")
if mode == "split":
    for call, name in (("wf_gang_order(&g);", "order"), ("wf_gang_masks(g, tail);", "masks"), ("wf_gang_edge(g, b);", "edges")):
        insert(call, "{ const uint64_t t0 = s2_stamp(); " + call +
               " s2_" + name + " += s2_stamp() - t0; s2_count++; }")
insert("return g.why;", r"""
    const uint64_t total = s2_stamp() - begin;
    fprintf(stdout, "%u\t%u\t%u\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\n", loop->line, g.latch - g.head - 1u,
            g.parts, empty1 - empty0, total, s2_count, s2_order, s2_masks, s2_edges);
    fflush(stdout);
    return g.why;""")
path.write_text(s)
