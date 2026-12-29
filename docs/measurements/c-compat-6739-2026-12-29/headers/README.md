# Compiler header APIs on Linux x86-64

[Buster source and compiler pins](../README.md) · [Surface by profile](surface.tsv) ·
[Header inclusion results](include.tsv) · [SSE2 calls and instructions](sse/README.md)

Including [x86intrin.h and cpuid.h](x.c) under GNU17 exposes 7,897 distinct
names with a function declaration or live function-like macro definition
across the pinned compilers. GCC exposes 7,730, Clang 7,621, and 7,454 occur
in both. These counts include internal helpers and incidental declarations
such as `posix_memalign`. They measure this header context alone. They cannot
be used as the number of applicable public intrinsics or as Buster pass counts.

## API index

| Profile | Function declarations | Function-like macro definitions | Functions with target context | Functions mentioning builtins |
| --- | ---: | ---: | ---: | ---: |
| GCC 16.2.0 -O0 | [5,805](O0/gcc-fns.tsv) | [1,954](O0/gcc-macros.tsv) | [5,294](O0/gcc-targets.tsv) | 5,215 |
| GCC 16.2.0 -O2 | [7,501](O2/gcc-fns.tsv) | [258](O2/gcc-macros.tsv) | [6,968](O2/gcc-targets.tsv) | 6,842 |
| Clang 23.1.4 -O0 | [5,399](O0/clang-fns.tsv) | [2,233](O0/clang-macros.tsv) | [5,345](O0/clang-targets.tsv) | 4,719 |
| Clang 23.1.4 -O2 | [5,399](O2/clang-fns.tsv) | [2,233](O2/clang-macros.tsv) | [5,345](O2/clang-targets.tsv) | 4,719 |

In [surface.tsv](surface.tsv), F means a function, M means a function-like
macro still defined at end of preprocessing and FM means both. A dash records
absence in this profile. GCC changes 1,696 forms between optimization levels.
Clang's forms are unchanged. For example, `_mm_shuffle_epi32` changes from
a macro to a function in GCC and stays a macro in Clang.

Join declarations to target metadata by name and header location. The
declaration files retain the compiler's spelling. GCC's `-aux-info` output
can repeat qualifiers. Clang also reports typedefs and enumerators. Macro
tables include object definitions, temporary macros, guards and redefinitions.
They give the form and direct builtin mentions, omitting replacement text.
Each function resolves to a declaration or a body. The latter is a lexical
scan of preprocessed lines between the signature and closing brace. Names
referenced transitively through other functions require separate tracing.

Target context records an explicit Clang target attribute or active GCC
target pragma. Width 0 means no vector width attribute was seen. A dash
means no explicit annotation or no direct builtin mention in that field.
On the default x86-64 target GCC can omit a conditional SSE2 pragma,
while Clang's `_mm_add_epi32` carries a target attribute. A macro can require
an ISA through its expansion. Establish the exact minimum ISA by checking
the documented contract and compiling calls with the feature enabled and
disabled. No feature threshold is inferred just from the spelling.

## Include controls

[include.tsv](include.tsv) tests 26 public headers in hosted and freestanding
GNU17. Each reference compiled all 52. At `ddd68523f` each Buster driver
compiled 50, with both `unwind.h` cases blocked by
[#6788](https://github.com/buster14a/buster/issues/6788). The translation unit
defines a trivial function after the include. A header can compile while
its inline bodies are unused. The [SSE2 tests](sse/README.md) illustrate that
difference. Continue with other public headers, profile-dependent declarations,
argument constraints, aliases, runtime effects and negative controls.

## Reproduction

Use a fresh directory, the [pinned GCC and Clang](../README.md) on Linux
x86-64, GCC executable in `ORACLE`, Clang on PATH and its LLVM 23.1.4
installation in `LLVM`. Set `LLVMREF` to the release root containing
`lib/libclang.so.23.1.4` and `BASE` to the baseline driver directory.
Run the following in Bash with [index.c](index.c),
[clang-index.c](clang-index.c) and [x.c](x.c). Use the same system headers
as the [baseline build](../README.md) for the include checks.

```bash
set -euo pipefail
export LC_ALL=C
gt=$(realpath "$("$ORACLE" -print-file-name=include)")
ct=$(realpath "$(clang -print-resource-dir)/include")
clang -std=c17 -O2 -Wall -Wextra -Werror index.c -o index
clang -std=c17 -O2 -Wall -Wextra -Werror -I"$LLVM/include" clang-index.c -o clang-index -L"$LLVMREF/lib" -lclang -Wl,-rpath,"$LLVMREF/lib"
for opt in O0 O2; do
    mkdir -p "$opt"
    "$ORACLE" -std=gnu17 -"$opt" -E -dD x.c > "$opt/gcc.e"
    "$ORACLE" -std=gnu17 -"$opt" -fsyntax-only -aux-info "$opt/x.h.aux" x.c
    clang -std=gnu17 -"$opt" -E -dD x.c > "$opt/clang.e"
    ./clang-index "$ct" x.c -std=gnu17 -"$opt" -resource-dir "$(clang -print-resource-dir)" > "$opt/clang-api.tsv"
    (
        cd "$opt"
        ./../index gcc "$gt" x.h.aux gcc.e gcc-fns.tsv gcc-macros.tsv gcc-targets.tsv
        ./../index clang "$ct" clang-api.tsv clang.e clang-fns.tsv clang-macros.tsv clang-targets.tsv
    )
done
for opt in O0 O2; do
    for v in gcc clang; do
        if test "$v" = gcc; then exe="$ORACLE"; else exe=clang; fi
        "$exe" -std=gnu17 -"$opt" -E -dM x.c |
            awk '$1=="#define"{sub(/[(].*/,"",$2);print $2}' | sort -u > "$opt/$v-live"
        (
            cd "$opt"
            {
                awk -F'\t' 'NR>1 && $2=="function"{print $1"\tF"}' "$v-fns.tsv"
                awk -F'\t' 'NR==FNR{live[$1]=1;next} $2=="macro" && ($1 in live) {print $1"\tM"}' "$v-live" "$v-macros.tsv"
            } | sort -u > "$v-callable"
        )
    done
done
{
    printf 'name\tgcc_O0\tgcc_O2\tclang_O0\tclang_O2\n'
    awk -F'\t' '
        FNR==1 {col++}
        {names[$1]++; k=$1 SUBSEP col; forms[k]=forms[k] $2}
        END{for(n in names){printf "%s",n; for(c=1;c<=4;c++){f=forms[n,c];printf "\t%s",length(f)?f:"-"};printf "\n"}}
    ' O0/gcc-callable O2/gcc-callable O0/clang-callable O2/clang-callable | sort
} > surface.tsv
```

```bash
set -euo pipefail
export LC_ALL=C
printf 'header\tdriver\tenvironment\tcompile\tobject\tfirst_diagnostic\n' > include.tsv
for header in x86intrin.h x86gprintrin.h immintrin.h mm_malloc.h cpuid.h mmintrin.h xmmintrin.h emmintrin.h pmmintrin.h tmmintrin.h smmintrin.h nmmintrin.h ammintrin.h mm3dnow.h stdarg.h stddef.h stdint.h limits.h float.h stdbool.h iso646.h stdalign.h stdnoreturn.h stdatomic.h stdckdint.h unwind.h; do
    printf '#include <%s>\nint marker(void) { return 7; }\n' "$header" > include.c
    for tag in gcc clang cc opt; do
        case "$tag" in
            gcc) args=("$ORACLE" -O2) ;;
            clang) args=(clang -O2) ;;
            cc) args=("$BASE/buster-cc") ;;
            opt) args=("$BASE/buster-opt" -O2) ;;
        esac
        for flag in -fhosted -ffreestanding; do
            log=$header.$tag.$flag
            rc=0
            timeout 30 "${args[@]}" -std=gnu17 "$flag" -c include.c -o "$log.o" > "$log.log" 2>&1 || rc=$?
            obj=no
            if [[ -s "$log.o" ]]; then obj=yes; fi
            msg=$(grep -m1 -E 'error:|fatal' "$log.log" || head -1 "$log.log")
            printf '%s\t%s\t%s\t%s\t%s\t%s\n' "$header" "$tag" "$flag" "$rc" "$obj" "${msg:--}" | tr -d '\r' >> include.tsv
        done
    done
done
```
