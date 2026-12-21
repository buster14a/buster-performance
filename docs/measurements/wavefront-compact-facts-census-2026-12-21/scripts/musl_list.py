import os
root = "/var/lib/buster-9700x/corpora/preprocessor-391e729af658/libc/musl/src"
subdirs = sorted(d for d in os.listdir(root) if not d.startswith(".") and os.path.isdir(os.path.join(root, d)))
seen = set()
for p in (0, 1):
    for sd in subdirs:
        d = os.path.join(root, sd, "x86_64") if p == 0 else os.path.join(root, sd)
        if not os.path.isdir(d):
            continue
        for fn in sorted(os.listdir(d)):
            if fn.endswith(".c") and fn not in seen:
                seen.add(fn)
                print(os.path.join(d, fn))
