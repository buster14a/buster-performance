#!/usr/bin/env bash
# build-tools.sh: the test tools of H (00bf3038) that the pilots use, into $COV/tools, and the corpora of `fetch-pinned wavefront` into $COV/inputs.
# wf_gen_replay is H's gen.c with one line corrected: H's gen_parse_token refuses the tokens of the `wide` mode (buster#7186). Only attribute.py uses it.
set -euo pipefail
cov=${COV:-/dev/shm/cov}
buster=${BUSTER:-/home/user/buster}
src=$cov/src-00bf3038
tools=$cov/tools
mkdir -p "$tools"
[ -d "$src" ] || git -C "$buster" worktree add -q --detach "$src" 00bf3038
cd "$src"
flags=(-O2 -w -Isrc)
pids=()
clang "${flags[@]}" src/tests/compiler/gen.c -o "$tools/wf_gen" -lm & pids+=($!)
clang "${flags[@]}" src/tests/compiler/calls.c -o "$tools/wf_calls" & pids+=($!)
clang "${flags[@]}" src/tests/compiler/tokfuzz.c -o "$tools/wf_tokfuzz" & pids+=($!)
clang "${flags[@]}" src/tests/compiler/opt/diff.c -o "$tools/wf_opt_diff" & pids+=($!)
clang "${flags[@]}" src/tests/compiler/gates.c -o "$tools/wf_gates" -lm & pids+=($!)
clang "${flags[@]}" -fno-strict-aliasing src/buster/tools/ci/fetch-pinned.c -o "$tools/fetch-pinned" & pids+=($!)
old='bool ok = strncmp(token, "init:", 5u) == 0 || strncmp(token, "expr:", 5u) == 0;'
grep -qF "$old" src/tests/compiler/gen.c
sed 's/strncmp(token, "expr:", 5u) == 0;/strncmp(token, "expr:", 5u) == 0 || strncmp(token, "wide:", 5u) == 0;/' src/tests/compiler/gen.c > "$tools/gen_replay.c"
clang "${flags[@]}" -Isrc/tests/compiler "$tools/gen_replay.c" -o "$tools/wf_gen_replay" -lm & pids+=($!)
for p in "${pids[@]}"; do wait "$p"; done
ls -la "$tools"
if [ ! -d "$cov/inputs" ]; then
    mkdir "$cov/inputs"
    "$tools/fetch-pinned" wavefront "$cov/inputs"
fi
du -sh "$cov/inputs"
