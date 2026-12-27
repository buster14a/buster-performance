# Reproduce C2

Use a disposable checkout of [buster](https://github.com/buster14a/buster) on Linux x86-64.
The [plan](PLAN.md) fixes the gates, sample, controls and admission rule.
All example commands use Bash, with absolute paths. Start at the directory containing this file.

## Inputs and tools

The first run used Debian 13, the repository's staged clang and LLVM 23.1.4, GCC 14.2.0,
GNU binutils 2.44, jq 1.7 and the vector host flags printed in the gate logs. Use the
[hosted-runner recipe](https://github.com/buster14a/buster/blob/26024aa7ff434c8013c06b9e750b89f694c0c2c9/docs/commands/wavefront.md#wf_gates).
Stage the toolchain and inputs before testing. The run has no hardware timing requirements
beyond a machine that can run this compiler. Directory `S` must be a **fresh** checkout of the pin.
Use the same path for every row. `A` is a fresh, writable scratch directory outside `S`.
Place the pinned clang, llvm-objdump and build tools on PATH.

```sh
set -euo pipefail
export LC_ALL=C TZ=UTC
ulimit -c 0
R=$PWD
S=/workspace/c2-src
A=/workspace/c2-work/replay
I=/workspace/c2-inputs
pin=26024aa7ff434c8013c06b9e750b89f694c0c2c9
cd "$S"
test "$(git rev-parse HEAD)" = "$pin"
git diff --exit-code "$pin"
sha256sum -c "$R/sources.sha256"
mkdir -p build "$A"
T=$S/build
V=$S/tests/wavefront/values
P=buster-wf-cc
clang -O2 tools/ci/fetch-pinned.c -o "$T/fetch-pinned"
# Run once during staging if the verified inputs are absent.
if ! test -d "$I/corpus"; then "$T/fetch-pinned" wavefront "$I"; fi
"$T/fetch-pinned" corpus --verify "$I/corpus"
mkdir -p "$I/raddebugger/build"
BUSTER_HOST_ARCH=vector ./build.sh print-host-flags > "$A/host.flags"
clang -O2 -Wall -Wextra -Werror tools/wavefront/wf_gates.c -o "$T/wf_gates"
clang -std=c17 -O2 -march=x86-64-v3 -maes -Isrc -fno-strict-aliasing \
    -Wall -Wextra -Werror -Wno-unused-function tools/wavefront/wf_objcheck.c -o "$T/wf_objcheck"
clang -std=gnu17 -O2 -Wall -Wextra -Werror "$R/capture.c" -o "$T/capture"
for tool in seed pair; do
    clang -std=c17 -O2 -Wall -Wextra -Werror "$R/$tool.c" -o "$T/$tool"
done
tool_sha=$(sha256sum "$T/wf_objcheck" | cut -d' ' -f1)
sed -n 's/\t.*$/-wf.o/p' "$R/units.tsv" | sort > "$A/objects.list"
```

`fetch-pinned wavefront` at this pin selects SQLite 3.53, musl 1.2.5 with generated
headers, Lua 5.4.8, c-testsuite `5c7275656d751de0e68b2d340a95b5681858ed07` and RAD
`5b0d5f67a46af5fffa52322e95a116dabf393103`. The SQLite, libc and frozen header archive's
`MANIFESTS.sha256` hashes to `391e729af6587355050881752558e790299cfe638c7dc7803bd028a8535ebcbd`.
RAD uses the system GUI headers. This host supplied the headers through read-only Debian package
overlays on `/usr/include` and `/usr/lib`. With the headers installed normally, omit those overlays.

## Capture and pair

Use the following commands offline. The published run used `bwrap --unshare-net` with a read-only
root, an ephemeral `/tmp` and `/dev/shm`, writable scratch and build directories, and a tmpfs on
`$I/raddebugger/build`. The two binds for each seed expose one generated file and an empty log
at their original working paths. No change to a tracked source file persists. For a small disk,
keep just the gate log, the gate directory's top-level logs and compiler, the captured objects and
the checker and replay files after each run. The original seeded runs kept the gate directory
on tmpfs and copied those files out. The following replay keeps it under `A` for inspection.

```sh
cd "$S"
test ! -e c2.hits
touch c2.hits
box=(bwrap --die-with-parent --unshare-net --ro-bind / / --dev /dev --proc /proc
     --tmpfs /tmp --tmpfs /dev/shm --bind "$A" "$A" --bind "$T" "$T"
     --tmpfs "$I/raddebugger/build")
# The standalone rule qualification only runs on pristine source.
"${box[@]}" "$T/wf_gates" --arch vector --inputs "$I" --only objcheck \
    --tmp "$A/controls" --keep-tmp > "$A/controls.log" 2>&1
"${box[@]}" "$T/wf_objcheck" --faults "$A/controls/objcheck/"{O0,O2}/shapes/shapes.o

# Run base first. An individual seed may be replayed by replacing the list after base.
for id in base $(awk 'NR>1 {print $1}' "$R/seeds.tsv"); do
    D=$A/$id
    mkdir "$D" "$D/objects" "$D/replay"
    bind=()
    if test "$id" != base; then
        read -r unit stage < <(awk -v k="$id" '$1==k {print $3,$4}' "$R/seeds.tsv")
        file=$S/src/buster/compiler/c_wavefront_$stage.c
        (cd "$R" && "$T/seed" "$id" "$stage" "$file") > "$D/source.c"
        touch "$D/c2.hits"
        bind=(--ro-bind "$D/source.c" "$file" --bind "$D/c2.hits" "$S/c2.hits")
    fi
    cd "$S"
    rc=0
    "${box[@]}" "${bind[@]}" env C2_OUT="$D/objects" "$T/wf_gates" \
        --arch vector --inputs "$I" --except objcheck --tmp "$D/gate" --keep-tmp \
        --clang "$T/capture" > "$D/gates.log" 2>&1 || rc=$?
    echo "$rc" > "$D/gates.rc"
    if test "$id" = X3; then
        test "$rc" != 0
        grep -m1 BUSTER_C2_UNDECLARED "$D/gates.log" "$D"/gate/build*.log
        test -z "$(ls -A "$D/objects")"
        continue
    fi
    cd "$D/objects"
    printf '%s\n' *-wf.o | sort | diff -u "$A/objects.list" -
    cp "$A/objects.list" ../objects.list
    rc=0
    "${box[@]}" "$T/wf_objcheck" --jobs 3 --mode O0 --producer "../gate/$P" \
        --record ../checker.jsonl @../objects.list > ../checker.log 2>&1 || rc=$?
    echo "$rc" > ../checker.rc
    if test "$id" != base; then
        cd "$D/replay"
        touch c2.hits
        "${box[@]}" "$D/gate/$P" -c -w "$V/$unit.c" -o sample.o
        cmp sample.o "../objects/$unit-wf.o"
    fi
    (cd "$R" && "$T/pair" "$id" "$D" "$tool_sha")
done
```

The replay's producer sees the same basename without the original source overlay because the
fault is compiled into that executable. An absent hit or a hit with identical bytes cannot prove
a missed error. `pair.c` checks the 690 physical link inputs, both binary identities, 230 unique
checker records, no fallbacks and the whole baseline pass or the attributed self rejection.
It prints the paired observations before any independent verdict. X3 has no pair.
To cross-check the primary checker, repeat the same checker command with `$A/controls/wf_objcheck`
and a fresh record. Only `tool_sha256` may differ. The gate builds with `-O3` and host flags.

## Independent observations

Link the supplied probes against the captured inputs one at a time. No probe imports either
verdict. The supplemental links deliberately change the data distance or supply a strong
definition. A failed supplemental link is evidence only with its specific diagnostic and a
successful identical clean link. A normal executable observation must finish normally.
`observe.c` exits 0 on the stated answer, 1 on an observed deviation and 2 on an invalid observation.

```sh
for unit in $(awk 'NR>1 && $2!="control" {print $3}' "$R/seeds.tsv" | sort -u); do
    d=$A/references/$unit
    mkdir -p "$d"
    cd "$d"
    clang -std=gnu17 -O0 -Wall -Wextra -Werror -I"$V" -DBUSTER_C2_"$unit" \
        -c "$R/observe.c" -o observe.o
    if ! gcc -std=gnu17 -O0 -w -c "$V/$unit.c" -o gcc.o 2>gcc.log; then
        case "$unit" in
            addr_const) sed -n '/^int ac_arr\[10\];$/p' "$V/$unit.c" ;;
            case_range) sed -n '/^int cr_int(int v)$/,/^}/p' "$V/$unit.c" ;;
            function_truth) sed '/^\/\/ Static objects whose values say it/,$d' "$V/$unit.c" ;;
            *) exit 1 ;;
        esac > excerpt.c
        gcc -std=gnu17 -O0 -w -c excerpt.c -o gcc.o
    fi
    for obj in "$A/base/objects/$unit-"{wf,clang}.o gcc.o; do
        clang -pthread observe.o "$obj" -lm -o check
        "${box[@]}" timeout 10 ./check
    done
done
cd "$A/references/function_truth"
clang -std=gnu17 -O0 -Wall -Wextra -Werror -I"$V" -DBUSTER_C2_function_truth \
    -DBUSTER_C2_STRONG -c "$R/observe.c" -o strong.o
for id in base $(awk 'NR>1 && $1!="X3" {print $1}' "$R/seeds.tsv"); do
    cd "$A/$id/replay"
    if test "$id" != base; then
        unit=$(awk -v k="$id" '$1==k {print $3}' "$R/seeds.tsv")
        clang -pthread "$A/references/$unit/observe.o" "../objects/$unit-wf.o" -lm -o observe
        rc=0
        "${box[@]}" timeout 10 ./observe > observe.out || rc=$?
        test "$rc" -le 1
        printf '%s %s ' "$id" "$rc"
        cat observe.out
    fi
    if test "$id" = base || test "$id" = R4; then
        clang -pthread -no-pie -Wl,-Tdata=0x600000 "$A/references/init_addr/observe.o" \
            ../objects/init_addr-wf.o -lm -o far && "${box[@]}" ./far || test "$id" = R4
    fi
    if test "$id" = base || test "$id" = Y3; then
        clang -pthread "$A/references/function_truth/strong.o" ../objects/function_truth-wf.o \
            -lm -o strong && "${box[@]}" ./strong || test "$id" = Y3
    fi
done
```

For the frame and symbol observations use GNU binutils on the original objects. The source
and the ABI determine the expected bounds. The checker uses LLVM for instruction decoding.

```sh
for id in base F1; do
    objdump -d --disassemble=cr_int "$A/$id/objects/case_range-wf.o"
done
for id in base Y1 Y4; do
    o=$A/$id/objects/case_conditional-wf.o
    readelf -WS "$o" | grep -E '\] \.text '
    readelf -Ws "$o" | grep -E ' (cc_places|cc_second)$'
    objdump -d --start-address=0x34 --stop-address=0x40 "$o"
done
for id in base Y2; do readelf -Ws "$A/$id/objects/addr_const-wf.o" | grep ' ac_arr$'; done
for id in base Y3; do readelf -Ws "$A/$id/objects/function_truth-wf.o" | grep ' ft_own_weak$'; done
for id in base R4; do
    objdump -dr --start-address=0x35 --stop-address=0x3c "$A/$id/objects/init_addr-wf.o"
done
```
