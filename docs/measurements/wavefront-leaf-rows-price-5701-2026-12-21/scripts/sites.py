#!/usr/bin/env python3
"""Gate 1 of buster#5701: IBS cycle-mode samples of B2's kernels by symbol group and, for K-Match, by line range.

usage: sites.py SITES_SYM SITES_SRCLINE
"""
import re
import sys

MATCH = re.compile(r"^wf_b2_soa_(match|try_match_rmw|can_fold_load|no_bar)")
LIVE = re.compile(r"^wf_b2_(soa_live|soa_dce|compute_|soa_rec_wl)")


def main():
    sym = {}
    for line in open(sys.argv[1]):
        m = re.match(r"\s*[0-9.]+%\s+(\d+)\s+\[(.)\]\s+(\S+)", line)
        if m:
            sym[(m.group(2), m.group(3))] = sym.get((m.group(2), m.group(3)), 0) + int(m.group(1))
    total = sum(sym.values())
    k_match = sum(n for (k, s), n in sym.items() if k == "." and MATCH.match(s))
    k_live = sum(n for (k, s), n in sym.items() if k == "." and LIVE.match(s))
    print("group\tsamples\tshare_of_all")
    print("all\t%d\t100.00" % total)
    print("k_livedce_symbols\t%d\t%.2f" % (k_live, 100.0 * k_live / total))
    print("k_match_symbols\t%d\t%.2f" % (k_match, 100.0 * k_match / total))
    for (k, s), n in sorted(sym.items(), key=lambda kv: -kv[1]):
        if k == "." and (MATCH.match(s) or LIVE.match(s)):
            print("  %s\t%d\t%.2f" % (s, n, 100.0 * n / total))
    lines = {}
    for line in open(sys.argv[2]):
        m = re.match(r"\s*[0-9.]+%\s+(\d+)\s+\[\.\]\s+(\S+)\s+(\S+):(\d+)\s*$", line)
        if m and MATCH.match(m.group(2)):
            key = (m.group(2), m.group(3), int(m.group(4)))
            lines[key] = lines.get(key, 0) + int(m.group(1))
    def rng(file, lo, hi, only=None):
        return sum(n for (s, f, l), n in lines.items() if f == file and lo <= l <= hi and (only is None or s == only))
    f = "c_wavefront_opt_b2_soa.c"
    if k_match == 0:
        return
    print()
    print("k_match_site\tsamples\tshare_of_k_match")
    for name, n in [
        ("main loop: block, word and bit loop, switch (2516-2545, wf_b2_soa_match)", rng(f, 2516, 2545, "wf_b2_soa_match")),
        ("ICONST case (2549-2567)", rng(f, 2549, 2567, "wf_b2_soa_match")),
        ("line 0 in wf_b2_soa_match (no source line)", rng(f, 0, 0, "wf_b2_soa_match")),
        ("wf_b2_soa_push_m, every caller (1789-1803)", rng(f, 1789, 1803)),
        ("wf_b2_soa_fold and wf_b2_soa_fold_mw, every caller (1585-1600)", rng(f, 1585, 1600)),
    ]:
        print("%s\t%d\t%.2f" % (name, n, 100.0 * n / k_match))


if __name__ == "__main__":
    main()
