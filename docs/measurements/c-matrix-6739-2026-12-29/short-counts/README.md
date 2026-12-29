# Counting zero bits in nonzero unsigned short operands

[Program](count16.c) · [400 compilation records](results.tsv)
· [Disassembly of the count functions](operations.txt)
· [Builtin query and target data](https://github.com/buster14a/buster-performance/tree/7fff996c6f/docs/measurements/c-matrix-6739-2026-12-29/isa-profiles)
· [Buster revision](https://github.com/buster14a/buster/commit/1b5372a663fd8636684854e9ed2fec25730ca04a)

The two spellings are `__builtin_clzs` and `__builtin_ctzs`. Their
argument is an unsigned short, with 16 value bits on this target.
They count leading and trailing zeros, respectively. All arguments in
the tests are nonzero. The zero case is deliberately outside these
observations.

GCC 16.2.0 and Clang 23.1.4 disagree on both availability and result
type. The observations match the symbolic signatures and feature masks
in [the declaration index](../index/x86.tsv).

| Compiler | x86-64 and v2 | v3, v4 and znver5 | Result when accepted |
| --- | --- | --- | --- |
| GCC | Undeclared | Accept both | unsigned short |
| Clang | Accept both | Accept both | int |
| buster-cc | Unknown | Unknown | Unverified |
| buster-opt with and without strict optimization | Unknown | Unknown | Unverified |

Both references accept the integer constant checks wherever the call
is available. All 12 linked executables pass the six nonzero values
with a volatile, post-incrementing subscript. The Buster configurations
reject all 240 translations and answer no to both queries. There is no
Buster execution or folding credit.

For an isolated leading count Clang uses a bit scan on baseline and
v2, then LZCNT on v3, v4 and znver5. The trailing count on baseline
disassembles as TZCNT on a 32-bit operand. For nonzero input this
encoding also computes the desired count as a prefixed BSF on older
processors. A mnemonic alone would overstate the ISA requirement.
GCC uses the 16-bit LZCNT or TZCNT in the profiles where the builtin
exists. The actual register widths are in the disassembly.

## Procedure

Use the [same executables and releases](https://github.com/buster14a/buster-performance/tree/7fff996c6f/docs/measurements/c-matrix-6739-2026-12-29/isa-profiles) in a copy
of this directory, with NEW set to the Buster executable directory.
The host capability guard runs before the v3 controls. Higher profiles
are compile-only. The first check reads a sentinel, result size, type
tag and closing sentinel. Type 1 is int and 2 is unsigned short. The
second check requires an integer constant expression. The third uses
the volatile runtime comparisons. The fourth isolates lowering. An
empty instruction match is recorded with a dash. Comparisons in the
third check can reduce to masks. No check invokes an unsupported ISA.

```bash
set -euo pipefail
export LC_ALL=C
printf 'int main(void) {return !__builtin_cpu_supports("x86-64-v3");}\n' > v3.c
"$ORACLE" -std=c17 -O2 -march=x86-64 v3.c -o validate-v3
./validate-v3
printf 'case\tdriver\tmode\tarch\tcheck\tcompile\tdata\tundefined\toperation\tlink\trun\tdiagnostic\n' > results.tsv
for k in 1 2;do
for tag in gcc clang cc opt strict;do
    case "$tag" in
        gcc) cmd=("$ORACLE" -O2) ;;
        clang) cmd=(clang -O2) ;;
        cc) cmd=("$NEW/buster-cc") ;;
        opt) cmd=("$NEW/buster-opt" -O2 --opt-list --opt-verify) ;;
        strict) cmd=("$NEW/buster-opt" -O2 --opt-strict --opt-list --opt-verify) ;;
    esac
    for arch in x86-64 x86-64-v2 x86-64-v3 x86-64-v4 znver5;do
        for mode in c17 gnu17;do
            flags=("-std=$mode" "-march=$arch" "-DBUSTER_CASE=$k")
            if test "$mode" = c17;then flags+=(-pedantic-errors);fi
            for check in 1 2 3 4;do
                file="$k.$tag.$mode.$arch.$check"
                rc=0;data=-;op=-;und=-;link=-;run=-
                "${cmd[@]}" "${flags[@]}" "-DBUSTER_CHECK=$check" -c count16.c -o "$file.o" > "$file.log" 2>&1 || rc=$?
                if test "$rc" = 0;then
                    if test "$check" = 1;then
                        objcopy -O binary --only-section=.data "$file.o" "$file.bin"
                        data=$(od -An -v -tu1 "$file.bin"|awk '{for(i=1;i<=NF;i++)print $i}'|paste -sd ,)
                        case "$data" in 97,*,98) ;; *) echo "unexpected $data";exit 1;;esac
                    elif [[ $check = 3 || $check = 4 ]];then
                        und=$(nm -u "$file.o"|awk '{print $NF}'|paste -sd ,)
                        objdump -d "$file.o" > "$file.s"
                        op=$(awk '/[ \t](lzcnt|tzcnt|bsf|bsr)[a-z]*[ \t]/{print}' "$file.s" | sed -E 's/^.*[[:blank:]]((lzcnt|tzcnt|bsf|bsr)[a-z]*)[[:blank:]].*$/\1/' |sort -u|paste -sd ,)
                        if [[ $check = 3 && ( $arch = x86-64 || $arch = x86-64-v3 ) ]];then
                            link=0
                            clang -no-pie "$file.o" -o "$file.bin" 2>> "$file.log" || link=$?
                            if test "$link" = 0;then run=0; timeout 5 "./$file.bin" || run=$?;fi
                        fi
                    fi
                else
                    test "$rc" = 1
                    test ! -f "$file.o"
                fi
                diag=$(sed -n -E '/(error:|warning:|undefined reference|refus)/{s/[[:blank:]]+/ /g;s/ +$//;p;q;}' "$file.log")
                printf '%s\t%s\t%s\t%s\t%d\t%d\t%s\t%s\t%s\t%s\t%s\t%s\n' "$k" "$tag" "$mode" "$arch" "$check" "$rc" "$data" "${und:--}" "${op:--}" "$link" "$run" "${diag:--}" >> results.tsv
            done
        done
    done
done
done
wc -lc results.tsv
awk -F '\t' 'NR>1&&$3=="c17"&&($4=="x86-64-v3"||$4=="x86-64")&&($2=="gcc"||$2=="clang"||$2=="cc"){print $1,$2,$4,$5,$6,$7,$9,$11}' results.tsv|head -18

for file in *.4.s;do cat "$file";done > operations.txt
```
