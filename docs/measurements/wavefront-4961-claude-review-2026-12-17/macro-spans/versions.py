import re, sys
# How many macro names change more than once (a second #define, or any #undef) in `clang -E -dD` output.
ev = {}
for line in open(sys.argv[1], errors="replace"):
    m = re.match(r"\s*#\s*(define|undef)\s+([A-Za-z_]\w*)", line)
    if m:
        ev.setdefault(m.group(2), []).append(m.group(1))
names = len(ev)
multi = sum(1 for v in ev.values() if len(v) > 1)
undef = sum(1 for v in ev.values() if "undef" in v)
print("macro names %d, changed more than once %d (%.1f%%), ever undefined %d" % (names, multi, 100.0 * multi / names, undef))
