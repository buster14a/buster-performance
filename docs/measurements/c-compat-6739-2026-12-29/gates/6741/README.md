# Conditional directives at 5b460ebbe

[Change for #6741](https://github.com/buster14a/buster/commit/5b460ebbeb48305a0d2c29579eca0da42e852559)
· [Full local gate](wf_gates.log) · [Conditional fixture](self-cond.log)
· [Binary hashes](binary-sha256.txt) · [Independent results](results.tsv)

All 16 default gates passed, including the QEMU host checks and ASan/UBSan.
The conditional fixture includes 40 malformed units and the positive corpus
both alone and in batches. The calls gate still reports its listed mismatches
and refusals. The source change is based on `5de6907c3`. Reproduce the build
from a clean source export, using the [pinned compiler](../../README.md),
`build/fetch-pinned wavefront` inputs, working tmpfs and /var/tmp, system
development packages from the Wavefront guide, and qemu-user. An earlier
run hit a read-only /var/tmp. A second run passed that fixture but failed
linking RAD because development links for X11 and its peers were absent.
Providing private scratch storage and the corresponding Debian development
links fixed both with no source or threshold changes.

```sh
clang -O2 -Wall -Wextra -Werror src/tests/compiler/gates.c -o ../wf_gates
../wf_gates --require-qemu --arch vector --inputs "$INPUTS" --tmp "$NEW" --keep-tmp
```

[valid.c](valid.c) requires each of three arms to match. Both baseline
drivers at `ddd68523f` reached the wrong #error under GNU17. Both new drivers
select all three intended arms. In C17 GCC 16.2.0 skips the new directives
in an inactive conditional. Clang 23.1.4 processes them as extensions and
warns. The new drivers follow Clang's selection without its warning.
Both references accept the source under GNU17 and C23. Buster's separate
mode selection change is [#6740](https://github.com/buster14a/buster/issues/6740).

The new drivers reject a missing name, a number and parenthesized text in a
live directive. [#6761](https://github.com/buster14a/buster/issues/6761)
tracks silently ignored trailing tokens. The reference compilers warn in
C23 and reject them with `-pedantic-errors`. [#6493](https://github.com/buster14a/buster/issues/6493)
tracks diagnostic severity. The candidate still ignores that flag here.

## Reproduce the 288 translations

In a fresh copy of this directory set `BASE` to the baseline binary
directory and `NEW` to the absolute path of the retained gate directory.
Use the [GCC and Clang references](../../inventory/README.md). Each row
reports the first diagnostic or optimizer listing and object presence.
No test unit is executed.

```sh
set -euo pipefail
export LC_ALL=C
printf 'driver\tcase\toptions\texit\tobject\tfirst_message\n' > results.tsv
for tag in gcc clang cc opt new-cc new-opt; do
    case "$tag" in
        gcc) args=("$ORACLE") ;;
        clang) args=(clang) ;;
        cc) args=("$BASE/buster-cc") ;;
        opt) args=("$BASE/buster-opt" -O2) ;;
        new-cc) args=("$NEW/buster-cc") ;;
        new-opt) args=("$NEW/buster-opt" -O2 --opt-list --opt-strict --opt-verify) ;;
    esac
    for mode in gnu17 c17 c17-strict gnu23 c23 c23-strict; do
        flags=("-std=${mode%-strict}")
        if [[ "$mode" == *-strict ]]; then flags+=(-pedantic-errors); fi
        for file in valid bad missing punct ifdef ifndef elifdef elifndef; do
            rc=0
            obj=$tag.$mode.$file.o
            "${args[@]}" "${flags[@]}" -c "$file.c" -o "$obj" >run.log 2>&1 || rc=$?
            present=no
            if test -s "$obj"; then present=yes; fi
            msg=$(head -1 run.log | tr '\t' ' ')
            printf '%s\t%s\t%s\t%d\t%s\t%s\n' "$tag" "$file" "${flags[*]}" "$rc" "$present" "${msg:--}" >> results.tsv
        done
    done
done
```
