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

`checks/inputs.sha256` includes the exact binaries, sections and SQLite objects. Debug paths can change the hashes of `bg` and `profile`. The important cross-check is byte equality of each release `.text` with the one used for its line numbers. `checks/unpadded.txt` gives `cmp -l` from each unpadded section to its sweep pad 0. Both differ only in seven bytes of alignment NOPs before the driver entry.

## Gates and comparisons

The default vector gate used QEMU, the host RAD headers and both parent drivers. The first run stopped at RAD because the system had `libX11.so.6` but lacked the development link `libX11.so`. After making the development links available, the second run re-entered the mandatory build gate and continued with RAD, skip, objcheck, opt, san, cxx and calls. See `checks/gates-1.log` and `checks/gates-2.log`. To run all 14 together on an equipped host use the first invocation below.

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

On this build machine the dependency setup for the gates was `bash "$R/kit/localgate" ...`, then `bash "$R/kit/localgate.final" ...`. These are local bind mounts for a Debian host without the development packages on its normal search paths. The streams tests used the first setup. `checks/debian-packages.txt` and `checks/debs.sha256` identify the extracted packages. Their files were unpacked under `$K/root`. `$K/headers` contained `/usr/include` plus those headers. The second setup also mounted a copy of `/usr/lib/x86_64-linux-gnu` with the packages' `lib*.so` symlinks added under `$K/syslib`. The QEMU binary was on the wrapper's path. With the headers, libraries, QEMU and Clang resource directory installed in the usual locations the wrappers are unnecessary.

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
    cmp "$K/census-$arm.tsv" "$R/profile/census-$arm.tsv"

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

The stream harness uses the project's `corpora.h`, a constant date and time, and the same host headers on both sides. One stream and a per-unit offset file per corpus preserve boundaries. For each function, `kit/ke-stream.h` defines a fixed header, arena use and the arrays through their respective counts, or the refusal text. Unused capacity is outside the result. Certificate allocation affects arena use, so compare like modes. See `checks/comparisons`, `checks/objects.sha256`, `checks/streams.sha256` and `checks/verified-streams.sha256`.

For the additional target checks apply `kit/march.patch` in a scratch copy of `kit` and compile the modified `streams.c` as above. It logs and continues after driver exit 1 so that rejected units can be compared. Append `-march=ARCH --opt-verify` for each of `x86-64-v3`, `x86-64-v4` and `znver5`, using new output directories. Compare both output trees, stdout and stderr. `checks/march.tsv` gives the target, revision, SHA-256 of `objects`, SHA-256 of `sums` and number of objects. The files named for each target give the counts and the five failed inputs. The first unmodified run stopped at musl's `fma.c` on the base.

## Profiling on the 9700X

Only the two release executables, named `base` and `head`, ran in these measurements. Use a private directory on the 9700X. The pinned machine copy of `sqlite3.c` has SHA-256 `0a409f1633283fa31a9126b11fbfd64a1991c5d30defad07e5745d4667f5e23d`. Run each comparison through the project's `exclusive.sh` with owner, title and link, `timeout -k 5 115 taskset -c 2 bash -euo pipefail`. The processor's online list, governor, kernel and perf version are in `profile/stat.log`. All processes start fresh, one at a time. The page cache can stay warm. Compiler output goes to a private per-arm path in `/dev/shm`. Use an unused prefix of your own.

```bash
sq=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
args=(-w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "-I$sq" "$sq/sqlite3.c" -O2)
```

For the fixed-period samples, use each `event period runs` row of `profile/events.tsv` in turn. Cycles, instructions and mispredictions each had their own paired comparison. The three cache counters ran sequentially in a separate paired cache comparison. The following is the command inside the hold for one row, with the input named `$event`. The logs keep the file hashes and observations before and after each run. The file names on the host start with `measure-base-head-`. The records omit that prefix.

```bash
id=measure-base-head-$event
perf record --no-buildid -e "$event:u" -c "$period" -o "$id.data" -- bash -ec '
    runs=$1
    shift
    for ((i=0;i<runs;i++)); do
        if ((i%2)); then arms=(head base); else arms=(base head); fi
        for arm in "${arms[@]}"; do
            ./"$arm" "$@" -o /dev/shm/k-emit-6b317451-"$arm".o
        done
    done
' loop "$runs" "${args[@]}"
sha256sum /dev/shm/k-emit-6b317451-{base,head}.o "$id.data"
perf script -i "$id.data" -F ip,sym,comm | awk -v id="$id" '
    $1=="base" || $1=="head" {
        by[$1" "$3]++
        if ($3 ~ /^wf_ke_|^wf_opt_emit_func/) hist[$1" "$2" "$3]++
    }
    END {
        for(i in hist) print i,hist[i] > id".ips"
        for(i in by) print i,by[i]
    }
' | sort -k1,1 -k3rn > "$id.syms"
```

The first four columns of `profile/EVENT.tsv` retain the stage samples in `.ips` (arm, hexadecimal IP, enclosing symbol, count). The last two columns give the debug line and the containing source function where identifiable. Line zero or `-` is unknown. Use `llvm-symbolizer --obj=DRIVER --no-inlines --functions=none --output-style=GNU` with `0x` prefixed addresses, plus the corresponding `emit.c`. The reducer uses IPs, not the debug line. `.syms` contains the two drivers' totals by symbol including unknowns. No launcher or child with another command name is counted.

`profile/windows.tsv` lists the selected ranges for these exact binaries, with columns for part, arm, start (inclusive) and end (exclusive) in hex. `base.asm` and `head.asm` list the code there, with GNU objdump's source locations. Use `nm -nS` and `objdump -d -Mintel --no-show-raw-insn -l --disassemble=SYMBOL` on the matching debug build. Recheck the ranges if a rebuild changes code placement.

- `support` covers the parameter/alloca predicate, `size` the physical-op loop and `indirect` the computed-goto scan or its guard.
- `incoming` covers the one-predecessor search including inlined edge setup.
- `batches` covers entry, capacity check, classification, stores, loop control and exit of `wf_ke_ops`. Expansion shares that symbol, so the remaining IPs are `other-ops`.
- `other-func` contains the rest of `wf_opt_emit_func`. `copies` is the separate `wf_ke_copies` symbol. `helpers` includes the other `wf_ke_*` symbols. The sum of the nine disjoint rows must equal all K-Emit symbol hits.
- `K-Match-symbol` is `wf_b2_soa_match`, the function where the alignment check now runs. The driver total includes all driver symbols. Separately compiled functions such as `memset` remain outside both stage totals.

### Independent counts

Whole-process `perf stat` used the same compiler arguments. The command below ran 31 pairs in each of three sets, checking the two object files after each pair. The first column is a zero-based round. Columns 2–8 are arm, event set, event, count, unit, time running and percent scheduled. The receipt includes all 744 rows and their hash. An extra status command **after** `head -24` in the surrounding shell had a stray separator and returned 2. That was after the pairs, comparisons, end observations and hash had completed. The reducer checks order, all counts, both arms and 100% scheduling.

```bash
id=measure-base-head-stat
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

A fixed retired-instruction period can repeatedly land on the same instruction in a deterministic compile. The following separate check varies the period across 96 recordings, each with two compiles per arm in base, head, head, base order. Each hit has its own period as weight. The extra rows with IP zero give totals for the driver and the K-Match symbol. The remaining rows contain only K-Emit addresses.

```bash
id=measure-base-head-vary
{
    cat /proc/loadavg
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | sed -n '1,10p'
    date -uIs
    sha256sum base head "$sq/sqlite3.c"
    : > "$id.tsv"
    for ((i=0;i<96;i++)); do
        p=$((271003 + 2 * ((11927 + 84151 * i) % 76009)))
        perf record --no-buildid -e instructions:u -c "$p" -o "$id.$i.data" -- bash -ec 'for arm in base head head base; do ./"$arm" "$@" -o /dev/shm/k-emit-6b317451-"$arm".o; done' loop "${args[@]}"
        perf script -i "$id.$i.data" -F ip,sym,comm | awk -v p="$p" '$1=="base" || $1=="head"{d[$1]++; if ($3=="wf_b2_soa_match")m[$1]++; if ($3~/^wf_ke_|^wf_opt_emit_func/)e[$1"\t"$2"\t"$3]++}
        END{for(i in d)printf "%d\t%s\t0\tdriver\t%d\n%d\t%s\t0\tmatch\t%d\n",p,i,d[i],p,i,m[i];for(i in e)printf "%d\t%s\t%d\n",p,i,e[i]}' >> "$id.tsv"
        cmp /dev/shm/k-emit-6b317451-{base,head}.o
    done
    date -uIs
    cat /proc/loadavg
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | sed -n '1,10p'
    sha256sum "$id".*.data "$id.tsv" /dev/shm/k-emit-6b317451-{base,head}.o
    wc -l "$id.tsv"
} > "$id.log" 2>&1
tail -4 "$id.log"
awk '$4~/^wf_ke_|^wf_opt_emit_func/{t[$2]+=$1*$5}END{for(a in t)print a,t[a]/192}' "$id.tsv"
```

To reproduce the published reductions locally use the preserved inputs.

```bash
cd "$R/profile"
clang -std=c17 -O2 -Wall -Wextra -Werror ../kit/parts.c -o "$K/parts"
clang -std=c17 -O2 -Wall -Wextra -Werror ../kit/whole.c -o "$K/whole"
"$K/parts" | cmp parts.tsv -
"$K/whole" < stat.tsv | cmp medians.tsv -
"$K/parts" --vary < vary.tsv | cmp instructions-varied.tsv -
```

The 96 recordings are concatenated in `profile/vary.tsv`. Check that the inferred K-Emit instruction count fell in each recording by grouping rows by period. Each recording has two compiles per side.

```bash
awk '$4 ~ /^wf_ke_|^wf_opt_emit_func/ {
    n[$1,$2]+=$1*$5/2
    periods[$1]=1
}
END {
    for (p in periods) {
        count++
        reduced+=(n[p,"head"] < n[p,"base"])
        saved+=n[p,"base"]-n[p,"head"]
    }
    printf "%d of %d lower, %.0f fewer instructions per compile\n",reduced,count,saved/count
    exit (count!=96 || reduced!=96)
}' vary.tsv
```

## Whole-driver placement check

Use the [timing guide](https://github.com/buster14a/buster/blob/c33ce43333341ccb471ef68c267d802968b35ec0/docs/commands/wavefront-timing.md) with a fresh build directory. Use your own session identifier in place of `OWNER`. The original owner was `codex-5993-6b317451`. The base here is the merge base of the recorded PR head. Providing the two revisions explicitly selects this pair even after main moves.

```bash
clang -O2 src/buster/tools/dev/bench.c -o build/wf_bench -lm
export BUSTER_SWEEP_DRIVER=buster-opt
export BUSTER_SWEEP_CORPORA=sqlite3,shell,lua33,musl1336,ctest220,raddbg,radbin,lnk
export BUSTER_SWEEP_BASE=44984253b78fc8c52df1d770e010955903999858
d=build/ke-sweep-c33ce4333
build/wf_bench --sweep build "$d" "$K/inputs" c33ce43333341ccb471ef68c267d802968b35ec0
build/wf_bench --sweep --clocks send "$d" OWNER "K-Emit costs and object identity (#5993)" https://github.com/buster14a/buster/issues/5993
build/wf_bench --sweep report "$d"
```

The manifest identifies the tool, inputs and drivers. Each round measures main, head, head and main in fresh processes. First passes have four copies per build and 13 to 25 rounds. A first pass above 1.01 requires a 25-round retest with eight copies. For each corpus the slowest placement after these retests decides the gate. The report checks all receipts and the bounds on early finishes.

The integrated pair was timed the same way with `BUSTER_SWEEP_BASE=efa06771c645c3a8c8e7e46de0f3f26d1d9bf397`, head `22a95ad5321bc102f9ee048e9598ae31f372b9cd` and the PR's link. `raw/`, `clocks.tsv` and `machine` beside each manifest come from the 9700X, and `report.md` is what `report` printed.

## The patch on later revisions

`kit/pair.sh NAME` takes `$K/p-NAME/base` and `$K/p-NAME/head`, two source trees, builds the stream driver and B2's sanitized self-test in both, and compares all eight corpora. `integration/later/pairs.txt` has the trees. The RAD units need `libxfixes-dev`, FreeType's headers and an empty `raddebugger/build` in the inputs, which the script makes.

```bash
git worktree add --detach "$K/p-main/base" 653e79c2766a3673a65f708c591d4e78c5148a8e
git worktree add --detach "$K/p-main/head" 653e79c2766a3673a65f708c591d4e78c5148a8e
(cd "$K/p-main/head" && git merge --no-commit --no-ff c33ce43333341ccb471ef68c267d802968b35ec0)
K="$K" R="$R" bash "$R/kit/pair.sh" main
```

For #6525 apply `integration/later/onto-6525.patch` to `814cf3b4d0090c1ae90c91056972d13475e7f842` instead of merging.
