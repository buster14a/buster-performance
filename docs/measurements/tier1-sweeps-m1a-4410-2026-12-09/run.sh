#!/bin/bash
# The 9700X record of buster#4410 Milestone 1a: each measurement under the lock on its own.
set -uo pipefail
D=~/buster-fast-bench/4410-antigravity
B=$D/buster/build/compiler
S=$D/inputs/sqlite3.c
L=$D/inputs/lua-5.4.8/src
R=$D/results-m1a-final
T=/tmp/m1a-final
V="--tier1-sweeps=back:0-16777215:20"
rm -rf "$R" "$T" && mkdir -p "$R" "$T" && cd "$T"
lock() {
    EXCLUSIVE_OWNER=antigravity-4410 EXCLUSIVE_TITLE="tier1 sweeps m1a (#4410)" EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/4410" ~/buster-fast-bench/exclusive.sh "$@"
}
{
    uname -a
    git -C "$D/buster" rev-parse HEAD
    sha256sum "$B" "$S" "$D/inputs/speedtest1.c" "$D/buster/src/buster/compiler/tier1_sweep.c"
    clang --version | sed -n '1p'
} > "$R/host.txt" 2>&1
: > "$R/busy.txt"
# 1. Whole compiles: user instructions and cycles, three runs each.
: > "$R/counts.txt"
for mode in "--tier1" "--tier1 --tier1-sweeps=back" "--tier1 $V" "--tier1 --tier1-passes=-inline" "--tier1 --tier1-passes=-inline --tier1-sweeps=back"; do
    for run in 1 2 3; do
        lock perf stat -x, -e instructions:u,cycles:u -o "$T/stat.txt" taskset -c 2 "$B" $mode --lanes 1 -c "$S" -o "$T/x.o" 2>> "$R/busy.txt"
        printf '%s\trun=%s\t%s\n' "$mode" "$run" "$(awk -F, '/instructions|cycles/ {printf "%s=%s ", $3, $1}' "$T/stat.txt")" >> "$R/counts.txt"
    done
done
# 2. The pipeline by part and by function: the CFG consumer's, the sweeps' (16-byte vectors on by default), and without vectors (:20).
lock taskset -c 2 "$B" --tier1 --tier1-function-work --lanes 1 -c "$S" -o "$T/base.o" 2> "$R/function-work-base.txt"
lock taskset -c 2 "$B" --tier1 --tier1-sweeps=back --tier1-function-work --lanes 1 -c "$S" -o "$T/back.o" 2> "$R/function-work-back.txt"
lock taskset -c 2 "$B" --tier1 $V --tier1-function-work --lanes 1 -c "$S" -o "$T/novec.o" 2> "$R/function-work-novec.txt"
lock taskset -c 2 "$B" --tier1 --tier1-passes=-inline --tier1-function-work --lanes 1 -c "$S" -o "$T/base-n.o" 2> "$R/function-work-noinline-base.txt"
lock taskset -c 2 "$B" --tier1 --tier1-passes=-inline --tier1-sweeps=back --tier1-function-work --lanes 1 -c "$S" -o "$T/back-n.o" 2> "$R/function-work-noinline-back.txt"
lock taskset -c 2 "$B" --tier1 --tier1-sweeps=none --lanes 1 -c "$S" -o "$T/none.o" 2>> "$R/busy.txt"
lock taskset -c 2 "$B" --tier1 --tier1-sweeps=back --lanes 8 -c "$S" -o "$T/back8.o" 2>> "$R/busy.txt"
lock taskset -c 2 "$B" --tier1 --tier1-sweeps=back:0-16777215:0 --lanes 1 -c "$S" -o "$T/back0.o" 2>> "$R/busy.txt"
{
    cmp "$T/base.o" "$T/none.o" && echo "sqlite3.c: --tier1's object and --tier1-sweeps=none's are the same bytes"
    cmp "$T/back.o" "$T/back8.o" && echo "sqlite3.c: --tier1-sweeps=back's object at one lane and at eight are the same bytes"
    cmp "$T/back.o" "$T/back0.o" && echo "sqlite3.c: --tier1-sweeps=back's object and back:0-16777215:0's are the same bytes"
    (cd "$T" && size base.o back.o novec.o base-n.o back-n.o)
} > "$R/objects.txt" 2>&1
# 3. Lua's units, each a compile, in one hold a mode.
for mode in base back; do
    x=""
    [ "$mode" = back ] && x="--tier1-sweeps=back"
    cat > "$T/lua.sh" <<EOS
#!/bin/bash
for f in $L/*.c; do
    taskset -c 2 "$B" --tier1 $x --tier1-function-work --lanes 1 -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -w -c "\$f" -o "$T/lua.o" 2>&1 | grep -E '^tier1(-sweeps|-function-work|-work)?\s' | sed "s|^|\$(basename "\$f")\t|" || true
done
EOS
    chmod +x "$T/lua.sh"
    lock "$T/lua.sh" > "$R/function-work-lua-$mode.txt" 2>> "$R/busy.txt"
done
# 4. The compile's time: measure-compile, --tier1 against --tier1 --tier1-sweeps=back.
lock taskset -c 2 "$B" measure-compile --runs 11 --variant --tier1-sweeps=back -- --tier1 --lanes 1 -c "$S" > "$R/measure-compile.txt" 2>&1
# 5. The generated code: speedtest1 and Lua's scripts, --tier1 against the sweeps (vectors on by default) and without vectors (:20).
rm -rf "$T/prog" && mkdir -p "$T/prog"
lock taskset -c 2 "$B" measure-tier1-programs --runs 11 --clang clang --sqlite "$D/inputs" --speedtest "$D/inputs" --lua "$L" --scripts "$D/inputs" --variant --tier1-sweeps=back --variant "$V" --directory "$T/prog" > "$R/programs.txt" 2>&1
echo "programs exit $?" >> "$R/programs.txt"
rm -rf "$T"
echo done > "$R/done"
