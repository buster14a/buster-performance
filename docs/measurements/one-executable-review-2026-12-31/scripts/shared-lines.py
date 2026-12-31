#!/usr/bin/env python3
# shared-lines.py OPT.i: how many lines of each walk's file are active in every pair of its inclusions. OPT.i is
# `clang -E HOST_FLAGS -fsigned-char -Isrc src/buster/app/opt.c`. A trivial line has only a brace or a bare keyword.
import collections, itertools, re, sys
FILES = ("lower_walk_expr.c", "lower_walk_body.c")
TRIVIAL = ("{", "}", ";", "};", "else", "break;", "continue;", "do")
seen, active, current, line = collections.Counter(), collections.defaultdict(dict), None, 0
for text in open(sys.argv[1], errors="replace"):
    marker = re.match(r'# (\d+) "([^"]*)"(.*)', text)
    if marker:
        name, line = marker[2].split("/")[-1], int(marker[1])
        if name in FILES and " 1" in marker[3]:
            seen[name] += 1
        current = (name, seen[name]) if name in FILES else None
        continue
    if current and text.strip():
        active[current][line] = text.strip()
    line += 1
for key, lines in active.items():
    print(*key, len(lines), "lines", next((t for t in lines.values() if t.startswith("static")), ""))
for a, b in itertools.combinations(active, 2):
    if a[0] == b[0]:
        common = [n for n in active[a] if active[b].get(n) == active[a][n]]
        print(a[0], a[1], b[1], "common", len(common), "not trivial", sum(active[a][n] not in TRIVIAL for n in common))
