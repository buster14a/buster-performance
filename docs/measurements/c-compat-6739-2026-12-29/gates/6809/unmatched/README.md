# Pack pop with a missing label and a nonempty stack

[Source](missing.c) · [Ten observations](policies.tsv) ·
[Head 39e0ef642](../README.md)

After a push labeled valid with alignment one, try to pop missing.
Clang 23.1.4 leaves the stack alone. Both Buster drivers and strict
optimization agree, with size 5 and alignment 1. GCC 16.2.0 warns and
pops one frame, giving size 8 and alignment 4. After the final pop
all configurations produce size 8 and alignment 4. This policy differs
from a named pop that finds its target below the top of the stack.

Use the same inputs as the [parent run](../README.md) with a fresh
directory containing missing.c.

```bash
set -euo pipefail
export LC_ALL=C
printf 'driver\tmode\tcompile\tobserved_size_align\tafter_size_align\tfirst_message\n' > policies.tsv
for tag in gcc clang cc opt strict; do
    case "$tag" in
        gcc) args=("$ORACLE" -O2) ;;
        clang) args=(clang -O2) ;;
        cc) args=("$NEW/buster-cc") ;;
        opt) args=("$NEW/buster-opt" -O2 --opt-list --opt-verify) ;;
        strict) args=("$NEW/buster-opt" -O2 --opt-list --opt-strict --opt-verify) ;;
    esac
    for mode in c17 gnu17; do
        flags=("-std=$mode")
        if test "$mode" = c17; then flags+=(-pedantic-errors); fi
        key=$tag.$mode
        rc=0 first=- last=-
        "${args[@]}" "${flags[@]}" -c missing.c -o "$key.o" > "$key.log" 2>&1 || rc=$?
        if test "$rc" = 0;then
            objcopy -O binary --only-section=.data "$key.o" data.bin
            read -r s a t b < <(od -An -v -tu1 data.bin)
            first=$s/$a
            last=$t/$b
        else
            test ! -f "$key.o"
        fi
        msg=$(head -1 "$key.log"|tr '\t' ' ')
        printf '%s\t%s\t%d\t%s\t%s\t%s\n' "$tag" "$mode" "$rc" "$first" "$last" "${msg:--}" >> policies.tsv
    done
done
cat policies.tsv
```
