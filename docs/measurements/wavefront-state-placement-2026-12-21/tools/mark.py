#!/usr/bin/env python3
# mark.py SOURCE_DIR NAMES.txt [SKIP...]: put preserve_none on the definitions and declarations of the named static functions.
import os
import re
import sys

root = sys.argv[1]
names = [line.strip().split("\t")[0] for line in open(sys.argv[2]) if line.strip()]
skip = set(sys.argv[3:])
names = [n for n in names if n not in skip]
pattern = re.compile(r"^((?:BUSTER_WF_\w+\s+)*static\s(?:__attribute__\(\([^)]*\)\)\s+)?[^=;(]*?\b(" + "|".join(re.escape(n) for n in names) + r")\()")
marked = set()
for directory, _, files in os.walk(root):
    for name in files:
        if not name.startswith("c_wavefront"):
            continue
        path = os.path.join(directory, name)
        lines = open(path).read().split("\n")
        changed = False
        for index, line in enumerate(lines):
            m = pattern.match(line)
            if m:
                lines[index] = "__attribute__((preserve_none)) " + line
                marked.add(m.group(2))
                changed = True
        if changed:
            open(path, "w").write("\n".join(lines))
print("marked", len(marked), "of", len(names), "missing", sorted(set(names) - marked)[:20])
