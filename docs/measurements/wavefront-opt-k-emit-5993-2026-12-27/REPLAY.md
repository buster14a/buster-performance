# Reproducing the K-Emit checks

Run the build and correctness commands in a clean Buster checkout of the head, with the repository's Clang 23.1.4 and LLVM tools on the path. Set `R` to the absolute path of this record. `K` is an empty scratch directory. The measurements used Debian 13 for building and the project's Ryzen 7 9700X for timing. The normal [Wavefront setup](https://github.com/buster14a/buster/blob/c33ce43333341ccb471ef68c267d802968b35ec0/docs/commands/wavefront.md) covers the inputs and tools.

## Drivers

```bash
set -euo pipefail
export K=$(mktemp -d)
mkdir -p build "$K/baseline"
base=44984253b78fc8c52df1d770e010955903999858
head=c33ce43333341ccb471ef68c267d802968b35ec0
test "$(git rev-parse HEAD)" = "$head"
git archive "$base" src | tar -xf - -C "$K/baseline"
git log -1 --format='%H %T' "$base" > "$K/baseline/revision"
clang -O2 src/buster/tools/ci/fetch-pinned.c -o build/fetch-pinned
build/fetch-pinned wavefront "$K/inputs"
clang -O2 -Wall -Wextra -Werror src/tests/compiler/gates.c -o build/wf_gates
clang -O2 -Wall -Wextra -Werror src/buster/tools/dev/bench.c -o build/wf_bench -lm
mapfile -d '' -t zen5 < <(BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags)
read -ra optc <<< "$(sed -n 's/^buster-opt compile //p' src/buster/app/drivers.flags)"
read -ra optl <<< "$(sed -n 's/^buster-opt link //p' src/buster/app/drivers.flags)"
read -ra ccc <<< "$(sed -n 's/^buster-cc compile //p' src/buster/app/drivers.flags)"
read -ra ccl <<< "$(sed -n 's/^buster-cc link //p' src/buster/app/drivers.flags)"
SQ="$K/inputs/corpus/sqlite"
sqargs=(-w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "-I$SQ" "$SQ/sqlite3.c" -O2)
sqargs+=(-isystem "$(clang -print-resource-dir)/include")
(cd "$K/baseline"
 clang "${zen5[@]}" "${ccc[@]}" -Isrc src/buster/app/cc.c -o buster-cc "${ccl[@]}")
for arm in base head; do
    src="$PWD"
    dbg=profile
    if test "$arm" = base; then src="$K/baseline"; dbg=bg; fi
    (cd "$src"
     clang "${zen5[@]}" "${optc[@]}" -Isrc src/buster/app/opt.c -o "$K/$arm" "${optl[@]}"
     clang "${zen5[@]}" "${optc[@]}" -gline-tables-only -Isrc src/buster/app/opt.c -o "$K/$dbg" "${optl[@]}")
    for d in "$arm" "$dbg"; do
        objcopy -O binary --only-section=.text "$K/$d" "$K/$d.text"
    done
    cmp "$K/$arm.text" "$K/$dbg.text"
    "$K/$arm" "${sqargs[@]}" -o "$K/$arm.o"
done
cmp "$K/base.o" "$K/head.o"
```

`checks/inputs.sha256` includes the exact binaries, sections and SQLite objects. Debug paths can change the hashes of `bg` and `profile`. The important cross-check is byte equality of each release `.text` with the one used for its line numbers. GNU `cmp -l` found only seven bytes of alignment NOPs different between each unpadded section and its sweep pad 0.

## Gates and comparisons

The default vector gate used QEMU, the host RAD headers and both parent drivers. The first run stopped at RAD because the system had `libX11.so.6` but lacked the development link `libX11.so`. After making the development links available, the second run re-entered the mandatory build gate and continued with RAD, skip, objcheck, opt, san, cxx and calls. The two sets of verdicts are in `checks/gate-summary.txt`. To run all 14 together on an equipped host use the first invocation below.

```bash
export UBSAN_OPTIONS=halt_on_error=1
gate=(build/wf_gates --arch vector --inputs "$K/inputs" --repo "$PWD" --clang "$(command -v clang)"
      --require-qemu --parent-cc "$K/baseline/buster-cc" --parent-opt "$K/base")
"${gate[@]}" --tmp "$K/tmp/gate-c33ce4333"
# For the continuation only
# "${gate[@]}" --tmp "$K/tmp/gate-c33ce4333-rest" --except self,tile,ctest,sqlite,lua,musl

san=(-std=c17 -O1 -fno-strict-aliasing -fsanitize=address,undefined -fno-omit-frame-pointer
     -Wall -Wextra -Werror -Wno-unused-function)
v3=(-march=x86-64-v3 -maes)
clang "${san[@]}" "${v3[@]}" -gline-tables-only -Isrc src/tests/compiler/opt/b2.c -o "$K/b2.v3" -lm
ASAN_OPTIONS=detect_leaks=1 "$K/b2.v3" --self-test
clang "${san[@]}" -DOLD "${zen5[@]}" -I"$K/baseline/src" "$R/kit/exercise.c" -lm -o "$K/exercise-base"
clang "${san[@]}" "${zen5[@]}" -Isrc "$R/kit/exercise.c" -lm -o "$K/exercise-head"
clang "${san[@]}" "${v3[@]}" -Isrc "$R/kit/exercise.c" -lm -o "$K/exercise-headv3"
for arm in base head headv3; do
    "$K/exercise-$arm" > "$K/exercise-$arm.out"
done
cmp "$K/exercise-base.out" "$K/exercise-head.out"
cmp "$K/exercise-base.out" "$K/exercise-headv3.out"
```

This build machine used temporary bind mounts for the normal Debian 13 development headers, X11 library symlinks, Clang's resource directory and QEMU.

## Separate untimed builds

The census adds counters to the original entry point and emitter. The stream check instead writes to descriptor 3 after each function. Neither change is present in any measured driver. Use a fresh directory per output. The overlays below replace just the files they name.

```bash
for arm in base head; do
    src="$PWD"
    if test "$arm" = base; then src="$K/baseline"; fi
    dst="$K/count-$arm"
    S=src/buster/compiler/opt/x86_64/emit.c
    T=src/buster/app/opt.c
    mkdir -p "$dst/$(dirname "$S")" "$dst/src/buster/app"
    cp "$src/$S" "$dst/$S"
    cp "$src/$T" "$src/src/buster/app/cc_start.c" "$dst/src/buster/app/"
    (cd "$dst"; patch -p1 < "$R/kit/census-$arm.patch")
    clang "${zen5[@]}" "${optc[@]}" -O1 -I"$dst/src" -I"$R/kit" -I"$src/src" "$dst/$T" -o "$dst/count" "${optl[@]}"
    "$dst/count" "${sqargs[@]}" --opt-strict -o "$dst/sqlite.o" 2>"$K/census-$arm.tsv"
    cmp "$K/base.o" "$dst/sqlite.o"
    awk -v col="$([ "$arm" = base ] && echo 2 || echo 3)" 'NR==FNR{value[$1]=$2;next} $1!="counter" && (!($1 in value) || value[$1]!=$col) {exit 1}' "$K/census-$arm.tsv" "$R/profile/selected-census.tsv"

    dst="$K/dump-$arm"
    mkdir -p "$dst/$(dirname "$S")"
    sed '/^static bool wf_opt_emit_func(/i #include <ke-stream.h>
         /^    out->refused = e.refused;/a\
    ke_stream(\&e, arena);
    ' "$src/$S" > "$dst/$S"
    (cd "$src"
     clang "${zen5[@]}" "${optc[@]}" -I"$dst/src" -I"$R/kit" -Isrc src/buster/app/opt.c -o "$K/stream-$arm" "${optl[@]}")
    "$K/stream-$arm" "${sqargs[@]}" --opt-strict -o "$K/$arm.dump.o" 3>"$K/$arm.dump"
    cmp "$K/base.o" "$K/$arm.dump.o"
done
cmp "$K/base.dump" "$K/head.dump"

clang -std=c17 -O2 -Wall -Wextra -Werror -Isrc "$R/kit/streams.c" -o "$K/streams"
for suffix in '' ver; do
    args=()
    if test "$suffix" = ver; then args=(--opt-verify); fi
    for arm in base head; do
        out="$K/str.$arm$suffix"
        "$K/streams" "$K/inputs" "$K/stream-$arm" "$out" "${args[@]}"
        (cd "$out"; sha256sum *.stream *.offsets > sums; sha256sum *.o > objects; sha256sum objects sums)
    done
    diff -qr "$K/str.base$suffix" "$K/str.head$suffix"
done
```

The stream harness uses the project's `corpora.h`, a constant date and time, and the same host headers on both sides. One stream and a per-unit offset file per corpus preserve boundaries. For each function, `kit/ke-stream.h` defines a fixed header, arena use and the arrays through their respective counts, or the refusal text. Unused capacity is outside the result. Certificate allocation affects arena use, so compare like modes. See `checks/comparisons` for the SHA-256 of each list.

For the additional target checks apply `kit/march.patch` in a scratch copy of `kit` and compile the modified `streams.c` as above. It logs and continues after driver exit 1 so that rejected units can be compared. Append `-march=ARCH --opt-verify` for each of `x86-64-v3`, `x86-64-v4` and `znver5`, using new output directories. Compare both output trees, stdout and stderr. `checks/march.tsv` gives the target, revision, SHA-256 of `objects`, SHA-256 of `sums` and number of objects. The first unmodified run stopped at musl's `fma.c` on the base.

## How to get the part estimates

[These receipts](profile/README.md) give the recording command and raw symbol totals. For each event, capture the IP rows in `.ips` with that command. The columns are arm, hex IP without `0x`, enclosing symbol and hit count. Two additional fields can carry the debug location and source function. The reducer ignores both. In a scratch copy of `profile`, put each event's `.syms` under `EVENT.syms` and the IP rows under `EVENT.tsv` with `- -` in the last two fields if the build has no debug lines. Use `llvm-symbolizer --obj=DRIVER --no-inlines --functions=none --output-style=GNU` with `0x` prefixed addresses for lines on the matching debug build.

`windows.tsv` lists the selected ranges for the original executables by part, arm, start (inclusive) and end (exclusive) in hex. Recheck boundaries with `objdump -d -Mintel --no-show-raw-insn -l --disassemble=SYMBOL` on the debug twin if placement changes. Each build's `wf_opt_emit_func` starts at `5076c0`. The base sizes from `50786f` to `507bb2` and the head from `50782b` to `507b33`. The head's two qword permutations feed `vpermt2d` at `5079d9` and `vpermt2b` at `5079e5`. `vptestmd` at `507a09` selects stack work. In `wf_ke_ops`, the branch at `52bad1` reaches the masked copy only for a plain leading op. Otherwise it goes directly to dispatch after retaining the capacity check.

```bash
clang -std=c17 -O2 -Wall -Wextra -Werror "$R/kit/parts.c" -o "$K/parts"
# In the copy with .syms, .tsv, windows.tsv and events.tsv
"$K/parts" > parts.tsv
```

Each hit contributes `period/runs`. The sums use instruction addresses for the selected ranges. Other addresses are assigned by enclosing symbol. `wf_ke_ops` includes `wf_ke_one`. The reducer checks the nine bins against the symbol hits before reporting each total.

## Whole-process counts

The following paired comparison used the same args as the samples, also pinned to CPU 2 in a hold. Its [receipt](profile/stat.log) includes the hash after all 744 rows and the objects, with load and process observations. A redundant status command following the completed capture in the surrounding shell had an extra separator and exited 2. The recorded data passed the count, order, hash and 100% scheduling checks, and all 93 object comparisons completed.

```bash
sq=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite; args=(-w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "-I$sq" "$sq/sqlite3.c" -O2); id=measure-base-head-stat
log="$id.tsv"
: >"$log"
{
    uname -smr
    grep -m1 'model name' /proc/cpuinfo
    cat /sys/devices/system/cpu/online /sys/devices/system/cpu/cpu2/cpufreq/scaling_governor
    perf version
    sha256sum base head "$sq/sqlite3.c"
    cat /proc/loadavg
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | sed -n '1,10p'
    date -uIs
    for ((i=0;i<31;i++)); do
        for group in cycles:u,instructions:u,branches:u,branch-misses:u cycles:u,cycles:k,minor-faults,task-clock ic_tag_hit_miss.instruction_cache_miss:u,op_cache_hit_miss.op_cache_miss:u,l2_cache_req_stat.dc_access_in_l2:u,l2_cache_req_stat.dc_hit_in_l2:u; do
            if ((i%2));then arms=(head base);else arms=(base head);fi
            for arm in "${arms[@]}"; do
                perf stat -x, -e "$group" -o "$id.one" -- ./"$arm" "${args[@]}" -o "/dev/shm/k-emit-6b317451-$arm.o"
                awk -F, -v OFS="\t" -v round=$i -v arm="$arm" -v group="$group" '!/^#/ && length($1)>0{print round,arm,group,$3,$1,$2,$4,$5}' "$id.one" >>"$log"
            done
            cmp /dev/shm/k-emit-6b317451-{base,head}.o
        done
    done
    date -uIs
    cat /proc/loadavg
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | sed -n '1,10p'
    sha256sum "$log" /dev/shm/k-emit-6b317451-{base,head}.o
    wc -l "$log"
} 2>&1 | tee "$id.log"
head -24 "$log"
```

Counters are in the order round, arm, event set, event, count, unit, time running and percent scheduled, tab separated. Use `kit/whole.c` for the medians, including L2 data accesses less hits **within** each observation. The recorded medians are in `profile/medians.tsv`.

```bash
clang -std=c17 -O2 -Wall -Wextra -Werror "$R/kit/whole.c" -o "$K/whole"
"$K/whole" < measure-base-head-stat.tsv
```
