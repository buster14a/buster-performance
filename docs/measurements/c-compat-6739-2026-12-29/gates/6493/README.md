# Pedantic diagnostics for sizeof on void at 61e77c13d

[Source](https://github.com/buster14a/buster/commit/61e77c13d410f5fca2d712e448ba25d12fcc0b2e)
· [Gate log](wf_gates.log) · [Binary hashes](binary-sha256.txt) ·
[Tests](ped.c) and [system header](sys/sysprobe.h) ·
[Results](results.tsv) · [Earlier checkpoint](before.tsv)

All 16 ordinary Wavefront gates passed, including ASan, UBSan and QEMU.
The separate unchanged [module check](modules-original.log) reports two
inherited findings on the lazy structure accessor, tracked at
[#6818](https://github.com/buster14a/buster/issues/6818).
[Comparing](modules-trial.log) with only the proposed name assignment from
[#6821](https://github.com/buster14a/buster/pull/6821) gives zero findings.
That comparison does not clear the unchanged gate. Require a clean check
on the integrated source before final qualification.

All three Buster configurations agree with GCC 16.2.0 on the exit status
of 96 compilations each. Each configuration produces 72 fresh object and
dependency pairs and removes both seeded outputs on all 24 errors.
The source is compiled only. GCC leaves a stale object and a fresh dependency
file on errors here. Clang removes the object and emits dependencies.

- At b718f8df7 case 14 missed the void operand in a nonselected generic
  association. Case 16 lost the declaration's extension scope during
  optimizer capture. Each now has the expected severity. The old exit
  counts matching GCC were 94/96 for buster-cc and 92/96 for each
  optimizer configuration.
- Case 7 uses a replacement from a system header. GCC suppresses the warning,
  as does Buster. Clang 23.1.4 reports it at the invocation and rejects it
  with pedantic errors. In case 8 all three compilers diagnose a void
  operand supplied by the caller when pedantic diagnostics are enabled.
- Case 9 has two occurrences. Both Buster drivers issue two warnings under
  `-pedantic`. With `-pedantic-errors` Buster stops on the first, whereas
  GCC and Clang report both. All three reject it.
- This is the first client of the shared policy for
  [#6493](https://github.com/buster14a/buster/issues/6493).
  No general extension or pointer-conversion diagnostic coverage is inferred.

Use the [build procedure](../6741/README.md) for each revision with
[these compilers](../../inventory/README.md). In a fresh directory put
the test file and the sys subdirectory, set `NEW` to the retained
Wavefront gate directory and `ORACLE` to the GCC driver. The cases
use C17 and GNU17 and vary severity independently of optimizer fallback.

```bash
set -euo pipefail
export LC_ALL=C
file_state() {
    if ! test -e "$1"; then
        printf missing
    elif cmp -s "$1" <(printf 'stale\n'); then
        printf stale
    elif test -s "$1"; then
        printf fresh
    else
        printf empty
    fi
}
printf 'case\tdriver\tmode\tseverity\tcompile\tobject\tdependencies\twarnings\terrors\tfirst_message\n' > results.tsv
for k in $(seq 1 16); do
    for tag in gcc clang cc opt strict; do
        case "$tag" in
            gcc) args=("$ORACLE" -O2) ;;
            clang) args=(clang -O2) ;;
            cc) args=("$NEW/buster-cc") ;;
            opt) args=("$NEW/buster-opt" -O2 --opt-list --opt-verify) ;;
            strict) args=("$NEW/buster-opt" -O2 --opt-strict --opt-list --opt-verify) ;;
        esac
        for mode in c17 gnu17; do
            for severity in default pedantic pedantic-errors; do
                key=$k.$tag.$mode.$severity
                printf 'stale\n' > "$key.o"
                printf 'stale\n' > "$key.d"
                rc=0
                flags=("-std=$mode" "-DBUSTER_CASE=$k" -isystem sys -MD -MF "$key.d")
                if test "$severity" != default; then flags+=("-$severity"); fi
                "${args[@]}" "${flags[@]}" -c ped.c -o "$key.o" > "$key.log" 2>&1 || rc=$?
                warns=$(grep -c 'warning:' "$key.log" || :)
                errs=$(grep -c 'error:' "$key.log" || :)
                msg=$(awk '/warning:|error:/{print;exit}' "$key.log" |tr '\t' ' ')
                printf '%d\t%s\t%s\t%s\t%d\t%s\t%s\t%s\t%s\t%s\n' "$k" "$tag" "$mode" "$severity" "$rc" \
                    "$(file_state "$key.o")" "$(file_state "$key.d")" "$warns" "$errs" "${msg:--}" >> results.tsv
            done
        done
    done
done
wc -l results.tsv
```

For the separate module check use the [comparison steps](../6818/README.md)
with this source export, purpose-built table and the unchanged checker.
