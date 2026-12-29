# Integer modes for the public unwind header

[Revision eacabcdf0](https://github.com/buster14a/buster/commit/eacabcdf0c01df55807d78c88ab42f6b972c125a) ·
[16 passing gates](wf_gates.log) · [Binary hashes](binary-sha256.txt) ·
[104 header checks](include.tsv) · [Query runs](query-runs.tsv) · [Differences](changes.tsv)

Both drivers on Linux x86-64 now compile all 26 headers in the
[GNU17 inclusion control](../../headers/README.md) with both hosted and
freestanding flags. The only status changes are `unwind.h` in the
four driver and environment combinations. Repeat the inclusion loop
with `BASE` set to the candidate directory and tags `cc opt`. No
names changed in the [8,491-name builtin query](../../inventory/README.md).
The [header declarations](../../runtime/README.md) are indexed separately.

## Cross-compiler calls

[Input](pair.c) · [40 compilations](compile.tsv) · [100 calls](runs.tsv)

C17 with pedantic errors and GNU17 were each tested with both environment
flags. The five configurations were GCC 16.2.0, Clang 23.1.4, buster-cc,
buster-opt at O2, and the same optimization with strict verification.
All 40 translation units compiled. All 100 programs linked and returned
zero. This tests `_Unwind_Word`, `_Unwind_Sword`, two register access
signatures, exception structure size, alignment and offsets, and calls
passing and returning a mixed signed and unsigned 16-byte pair. The
freestanding object files are exercised in a hosted executable. The
control does not raise an exception or verify stack traversal.

Use the [pinned tools](../../README.md), `NEW` for the two candidate
drivers and a fresh `$WORK/unwind` with pair.c.

```bash
set -euo pipefail
cd "$WORK/unwind"
export LC_ALL=C
printf 'case\tdriver\trole\texit\tdetails\n' > compile.tsv
printf 'case\tcaller\tcallee\tlink\trun\n' > runs.tsv
tags=(gcc clang cc opt strict)
for k in c17.hosted c17.freestanding gnu17.hosted gnu17.freestanding; do
    for tag in "${tags[@]}"; do
        case "$tag" in
            gcc) args=("$ORACLE" -O2 -Wall -Wextra -Werror) ;;
            clang) args=(clang -O2 -Wall -Wextra -Werror) ;;
            cc) args=("$NEW/buster-cc") ;;
            opt) args=("$NEW/buster-opt" -O2 --opt-list --opt-verify) ;;
            strict) args=("$NEW/buster-opt" -O2 --opt-strict --opt-list --opt-verify) ;;
        esac
        for role in caller callee; do
            flags=("-std=${k%.*}" "-f${k#*.}")
            if [[ "$k" == c17.* ]]; then flags+=(-pedantic-errors); fi
            if test "$role" = callee; then flags+=(-DCALLEE); fi
            obj=$k.$tag.$role.o
            rc=0
            "${args[@]}" "${flags[@]}" -c pair.c -o "$obj" > "$obj.log" 2>&1 || rc=$?
            details=$(tr '\t' ' ' < "$obj.log" | paste -sd '|' -)
            printf '%s\t%s\t%s\t%d\t%s\n' "$k" "$tag" "$role" "$rc" "${details:--}" >> compile.tsv
            if test "$rc" = 0; then test -s "$obj"; else test ! -f "$obj"; fi
        done
    done
    for a in "${tags[@]}"; do
        for b in "${tags[@]}"; do
            link=-
            run=-
            if test -f "$k.$a.caller.o" && test -f "$k.$b.callee.o"; then
                link=0
                clang -no-pie "$k.$a.caller.o" "$k.$b.callee.o" -o pair || link=$?
                if test "$link" = 0; then
                    run=0
                    timeout 5 ./pair || run=$?
                fi
            fi
            printf '%s\t%s\t%s\t%s\t%s\n' "$k" "$a" "$b" "$link" "$run" >> runs.tsv
        done
    done
done

```
