# lincmds.py LOG OUT OPTS: from `make -n V=1` output, one line a C file: source, then its -I/-D/-U/-include/-isystem/-std options (NUL-free, tab separated).
# OPTS gets every other distinct option with the number of files that use it.
import re, shlex, sys, collections
seen, other = {}, collections.Counter()
for l in open(sys.argv[1], errors="replace"):
    for m in re.finditer(r"(?:^|;\s*|\$\$'? HUP;\s*)(clang -Wp,-MMD,.*? -c -o \S+ \S+\.c)(?=\s|;|$)", l):
        c = m.group(1)
        if "'\\''" in c: continue
        try: w = shlex.split(c)
        except ValueError: continue
        src = w[-1]
        if src in seen: continue
        keep, i = [], 1
        while i < len(w) - 1:
            a = w[i]
            if a in ("-include", "-isystem", "-I", "-D", "-U"): keep += [a, w[i + 1]]; i += 2; continue
            if a in ("-c",): i += 1; continue
            if a == "-o": i += 2; continue
            if a[:2] in ("-I", "-D", "-U") or a in ("-nostdinc",) or a.startswith("-std="): keep.append(a)
            elif not a.startswith("-Wp,-MMD"): other[a] += 1
            i += 1
        seen[src] = keep
with open(sys.argv[2], "w") as f:
    for s, k in sorted(seen.items()): f.write("\t".join([s] + k) + "\n")
with open(sys.argv[3], "w") as f:
    for a, n in other.most_common(): f.write(f"{n}\t{a}\n")
print(len(seen), "files,", len(other), "other options")
