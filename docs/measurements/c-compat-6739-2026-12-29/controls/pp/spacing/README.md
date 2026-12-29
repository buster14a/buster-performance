# Stringification after GNU variadic comma elision

[Twenty inputs](spacing.c) · [Eighty results](spacing.tsv) ·
[Parent controls](../README.md) · [#6799](https://github.com/buster14a/buster/issues/6799)

Compare the string between the bracket sentinels. GCC 16.2.0 and Clang
23.1.4 agree on all twenty. Both Buster drivers at ddd68523f match ten.

- 2, 6, 14 drop the comma with an explicitly empty variadic argument.
- 4, 8, 16, 18, 19 lose the space before the first variadic token.
- 9, 11 introduce a space absent at the invocation.
- 1, 5, 13 omit the variadic argument entirely. 17 expands to empty.
  Both behaviors match the references in those cases.

The first twelve vary spacing on either side of the paste operator and
after the comma in the invocation, 13–16 use a GNU named argument and
17–20 use replacement, rescan or multiple variadic tokens.

Use the [baseline drivers](../../../README.md) in `NEW`, pinned GCC in
`ORACLE` and Clang on PATH. Work in a fresh directory with the source.

```bash
set -euo pipefail
export LC_ALL=C
printf 'case\tdriver\texit\ttext\n' > spacing.tsv
for k in $(seq 1 20); do
    for tag in gcc clang cc opt; do
        case "$tag" in
            gcc) args=("$ORACLE" -O2) ;;
            clang) args=(clang -O2) ;;
            cc) args=("$NEW/buster-cc") ;;
            opt) args=("$NEW/buster-opt" -O2 --opt-list --opt-verify) ;;
        esac
        rc=0
        "${args[@]}" -std=gnu17 -DBUSTER_CASE="$k" -c spacing.c -o result.o > log 2>&1 || rc=$?
        value=-
        if test "$rc" = 0; then
            objcopy -O binary --only-section=.data result.o data.bin
            value=$(tr -d '\000' < data.bin)
            test "${value:0:1}" = '['
            test "${value: -1}" = ']'
        fi
        printf '%d\t%s\t%d\t%s\n' "$k" "$tag" "$rc" "$value" >> spacing.tsv
    done
done
awk -F'\t' 'NR>1 && $2=="gcc" {printf "%2d ",$1} NR>1{printf "%-14s",$4} $2=="opt"{print ""}' spacing.tsv
```
