# Which December 29 failures remain on December 31?

[Source at 121f20e2c](https://github.com/buster14a/buster/commit/121f20e2cd45f65504e7a6a24e8e15cac48b23d1)
· [Driver digests](binary-sha256.txt) · [Handoff](https://github.com/buster14a/buster/issues/6739#issuecomment-8253651846)

I ran 214 separate cases in two modes each on Linux x86-64, for 2,140
compile, link and execution results across five configurations. Both Buster
drivers produced the expected result in 428 of 428 runs each. With
`--opt-strict`, 420 passed and eight translations failed. Clang passed
428 and GCC passed 412. These counts describe the selected cases.
There is no speed measurement or gate verdict for this build.

| C file | Cases and results | -std modes | Buster passes per mode | DeepSeek Flash job or source |
| --- | ---: | --- | --- | --- |
| [cctype90](cctype90/cctype90.c) | [16](cctype90/results.tsv) | c90 gnu90 | all | 261229-114348-e93f |
| [cstring90](cstring90/cstring90.c) | [16](cstring90/results.tsv) | c90 gnu90 | all | 261229-114353-a6dd |
| [ctypegeneric99](ctypegeneric99/ctypegeneric99.c) | [16](ctypegeneric99/results.tsv) | c99 gnu99 | all | 261229-114358-35fe |
| [cstdalign11](cstdalign11/cstdalign11.c) | [16](cstdalign11/results.tsv) | c11 gnu11 | all | 261229-114403-cb24 |
| [cstdfloat90](cstdfloat90/cstdfloat90.c) | [16](cstdfloat90/results.tsv) | c90 gnu90 | all | 261229-120457-c659 |
| [cstring99](cstring99/cstring99.c) | [16](cstring99/results.tsv) | c99 gnu99 | all | 261229-120501-a2a5 |
| [cstdint11](cstdint11/cstdint11.c) | [16](cstdint11/results.tsv) | c11 gnu11 | all | 261229-120506-843c |
| [cfuncproto90](cfuncproto90/cfuncproto90.c) | [16](cfuncproto90/results.tsv) | c90 gnu90 | strict 13 | 261229-120511-12f9 |
| [atomics](atomics/atomics.c) | [34](atomics/results.tsv) | c11 gnu17 | all | earlier atomic controls |
| [step](step/step.c) | [4](step/results.tsv) | c11 gnu17 | all | earlier atomic controls |
| [cstdatomic17](cstdatomic17/cstdatomic17.c) | [16](cstdatomic17/results.tsv) | c17 gnu17 | all | 261229-085137-6a44 |
| [catomicdecl17](catomicdecl17/catomicdecl17.c) | [16](catomicdecl17/results.tsv) | c17 gnu17 | all | coordinator |
| [cfptr90](cfptr90/cfptr90.c) | [16](cfptr90/results.tsv) | c90 gnu90 | strict 15 | 261229-112035-a8ea |

## What changed

* The [earlier atomic API run](../../c-compat-6739-2026-12-29/controls/atomic/README.md)
  had 2/34 passing. After [#6797](https://github.com/buster14a/buster/pull/6797),
  [#6815](https://github.com/buster14a/buster/pull/6815) and
  [#6849](https://github.com/buster14a/buster/pull/6849), all 34 now pass
  under each Buster configuration. In cases 18–21 the C pointer operation
  advances two int elements. The four step controls return 0 for eight bytes
  in Clang and Buster. GCC returns 2 for two bytes in each mode. The two
  [other C17 atomic suites](../objects/README.md) now pass all 32 cases.
  These are single-threaded language and API checks. Concurrency guarantees,
  floating operands in [#7184](https://github.com/buster14a/buster/issues/7184)
  and lone builtin identifiers in [#7185](https://github.com/buster14a/buster/issues/7185)
  need separate evidence.
* [The earlier real tgmath tests](prior/ctypegeneric99/results.tsv) all
  stopped at Clang's overloadable attribute on [1b5372a66](https://github.com/buster14a/buster/commit/1b5372a663fd8636684854e9ed2fec25730ca04a).
  After [#6969](https://github.com/buster14a/buster/pull/6969), all 16 now
  pass in C99 and GNU99 in all five configurations. The source checks
  widths and values for real arguments. This does not cover every complex
  overload. The same [prior](prior) directory includes the three unchanged
  16-case character classification, string and alignment suites. All 640
  prior rows are separate from the 2,140 current results.
* In strict optimization the nested prototype in cfptr90 case 5 and
  cfuncproto90 case 10 remains refused in both modes. See
  [#6919](https://github.com/buster14a/buster/issues/6919).
  Cases 8 and 13 of cfuncproto90 isolate local function declarations
  through a typedef, [#7189](https://github.com/buster14a/buster/issues/7189).
  The ordinary optimized driver succeeds with its fallback available.

## Reproduction

Use the [pinned GCC and Clang tools and resource headers](../../c-compat-6739-2026-12-29/README.md).
Build from the source revision above in a clean tree with OUT an absolute
writable build directory. This uses the project's vector host flags.
The generated C programs target the ordinary x86-64 ABI.

```bash
set -euo pipefail
mapfile -d '' -t arch < <(BUSTER_HOST_ARCH=vector ./build.sh print-host-flags)
for app in cc opt; do
    read -ra cf <<<"$(awk -v d="buster-$app" '$1==d && $2=="compile"{ $1=$2=""; print }' src/buster/app/drivers.flags)"
    read -ra lf <<<"$(awk -v d="buster-$app" '$1==d && $2=="link"{ $1=$2=""; print }' src/buster/app/drivers.flags)"
    clang "${arch[@]}" "${cf[@]}" -Isrc -c "src/buster/app/$app.c" -o "$OUT/$app.o"
    clang "${arch[@]}" "$OUT/$app.o" "${lf[@]}" -o "$OUT/buster-$app"
done
(cd "$OUT" && sha256sum buster-cc buster-opt)
```

Set NEW to OUT and ORACLE to the GCC 16.2.0 compiler command. Run the
following from a fresh copy of the case directory with the source name,
case count and modes from that row. For ctypegeneric99 add `-lm` after
the object on the Clang link command as shown. A dash records a phase
that was never reached. The logged diagnostics include the optimizer listing.

```bash
SRC=ctypegeneric99.c
LAST=16
TAGS="gcc clang cc opt strict"
MODES="c99 gnu99"
set -euo pipefail
export LC_ALL=C
printf 'case\tdriver\tmode\tcompile\tlink\trun\tmessages\n' > results.tsv
for k in $(seq 1 "$LAST"); do
    for tag in $TAGS; do
        case "$tag" in
            gcc) args=("$ORACLE" -O2) ;;
            clang) args=(clang -O2) ;;
            cc) args=("$NEW/buster-cc") ;;
            opt) args=("$NEW/buster-opt" -O2 --opt-list --opt-verify) ;;
            strict) args=("$NEW/buster-opt" -O2 --opt-strict --opt-list --opt-verify) ;;
        esac
        for mode in $MODES; do
            flags=("-std=$mode" "-DBUSTER_CASE=$k")
            if [[ "$mode" == c* ]]; then flags+=(-pedantic-errors); fi
            obj=$k.$tag.$mode.o
            compile=0
            link=-
            run=-
            "${args[@]}" "${flags[@]}" -c "$SRC" -o "$obj" > "$obj.log" 2>&1 || compile=$?
            if [[ "$compile" = 0 ]]; then
                test -s "$obj"
                link=0
                clang -no-pie "$obj" -lm -o sample 2>> "$obj.log" || link=$?
                if [[ "$link" = 0 ]]; then
                    run=0
                    timeout 5 ./sample || run=$?
                fi
            else
                test ! -f "$obj"
            fi
            details=$(tr '\t' ' ' < "$obj.log" | paste -sd '|' -)
            printf '%s\t%s\t%s\t%d\t%s\t%s\t%s\n' "$k" "$tag" "$mode" "$compile" "$link" "$run" "${details:--}" >> results.tsv
        done
    done
done
```
