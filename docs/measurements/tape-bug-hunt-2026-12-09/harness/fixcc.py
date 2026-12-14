#!/usr/bin/env python3
# fixcc.py in.c out.c : wrap literals clang's -Wconstant-conversion names in explicit casts (same semantics, no warning)
import re, subprocess, sys
src, dst = sys.argv[1], sys.argv[2]
text = open(src).read()
pat = re.compile(r"^[^:]+:(\d+):(\d+): warning: implicit conversion from '[^']*' to '([^']*)'.*\[-Wconstant-conversion\]")
lit = re.compile(r"\(-?[0-9][0-9a-fA-FxXuUlL]*\)|-?[0-9][0-9a-fA-FxXuUlL]*")
for _ in range(4):
    open(dst, "w").write(text)
    err = subprocess.run(["clang", "-fsyntax-only", "-fno-caret-diagnostics", "-I/usr/include/csmith", "-Wno-everything", "-Wconstant-conversion", "-ferror-limit=0", dst], capture_output=True, text=True).stderr
    edits = {}
    for line in err.splitlines():
        m = pat.match(line)
        if m:
            edits[(int(m.group(1)), int(m.group(2)))] = m.group(3)
    if not edits:
        break
    lines = text.split("\n")
    for (ln, col), ty in sorted(edits.items(), reverse=True):
        s = lines[ln - 1]
        m = lit.match(s, col - 1)
        if m:
            lines[ln - 1] = s[:m.start()] + "((" + ty + ")" + m.group(0) + ")" + s[m.end():]
    text = "\n".join(lines)
open(dst, "w").write(text)
