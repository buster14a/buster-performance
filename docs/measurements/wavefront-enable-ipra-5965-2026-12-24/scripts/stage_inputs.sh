#!/usr/bin/env bash
set -euo pipefail
. "$HOME/buster-fast-bench/5965-agy/scripts/corp.sh"
if [ ! -d "$IN/raddebugger" ]; then
  BUSTER_WAVEFRONT_CORPUS_SOURCE=/var/lib/buster-9700x/corpora/preprocessor-391e729af658 \
    "$ROOT/bin-tools/fetch-pinned" wavefront "$IN"
fi
# Build musl1336.list matching wf_bench_corpora.c (x86_64 overrides generic, C-sorted).
python3 - "$CORP/libc/musl/src" "$ROOT/musl1336.list" <<'PY'
import os, sys
root, out = sys.argv[1], sys.argv[2]
seen = set()
files = []
dirs = sorted(d for d in os.listdir(root) if os.path.isdir(os.path.join(root, d)))
for pass_idx in (0, 1):
    for d in dirs:
        sub = os.path.join(root, d, "x86_64") if pass_idx == 0 else os.path.join(root, d)
        if not os.path.isdir(sub):
            continue
        for f in sorted(os.listdir(sub)):
            if not f.endswith(".c"):
                continue
            p = os.path.join(sub, f)
            if not os.path.isfile(p) or os.path.islink(p):
                continue
            if f in seen:
                continue
            seen.add(f)
            files.append(p)
assert len(files) == 1336, f"expected 1336 musl files, got {len(files)}"
with open(out, "w") as fp:
    fp.write("\n".join(files) + "\n")
print(f"wrote {len(files)} musl units to {out}")
PY
lua_n=$(LC_ALL=C ls "$IN"/lua/src/*.c | grep -v -e '/luac\.c$' | wc -l)
test "$lua_n" -eq 33 || { echo "expected 33 lua units, got $lua_n" >&2; exit 1; }
echo "inputs ready: lua=$lua_n musl=1336"
