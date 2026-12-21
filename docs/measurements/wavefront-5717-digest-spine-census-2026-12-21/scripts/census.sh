#!/bin/bash
# census.sh MODE ROOT OUT [WORKLOAD...]
#   MODE      validate | census | bench
#   ROOT      a directory with corpus/ (sqlite, libc/musl, musl-generated), lua/src, raddebugger/, lua33.list, musl1336.list
#   OUT       where results go
# CLANG names the clang that answers predefines, __has_* queries and the oracle runs (default: clang).
# PPSPINE names the tool (default: next to this script). PIN prefixes timed runs (for example "taskset -c 2").
set -u
mode=$1; root=$(realpath "$2"); out=$3; shift 3
here=$(dirname "$(realpath "$0")")
CLANG=${CLANG:-clang}
PPSPINE=${PPSPINE:-$here/ppspine}
PIN=${PIN:-}
mkdir -p "$out"; out=$(realpath "$out")
all="sqlite3 lua33 musl1336 raddbg radbin lnk"
[ $# -gt 0 ] && all="$*"
c=$root/corpus; m=$c/libc/musl
sys=$("$CLANG" -E -v -x c /dev/null 2>&1 | sed -n '/<...> search starts/,/End of search/p' | sed '1d;$d' | sed 's/^ *//')
res=$("$CLANG" -print-resource-dir)

workload()
{
    cwd=$root; std=; nostd=0; units=()
    case $1 in
        sqlite3)
            flags=(-w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "-I$c/sqlite"); units=("$c/sqlite/sqlite3.c") ;;
        lua33)
            flags=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c)
            while read -r f; do units+=("$root/lua/src/$(basename "$f")"); done < "$root/lua33.list" ;;
        musl1336)
            flags=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 "-I$m/arch/x86_64" "-I$m/arch/generic" "-I$c/musl-generated/obj/src/internal" "-I$m/src/include"
                   "-I$m/src/internal" "-I$c/musl-generated/obj/include" "-I$m/include")
            nostd=1
            while read -r f; do units+=("$m/${f#*/libc/musl/}"); done < "$root/musl1336.list" ;;
        raddbg|radbin|lnk)
            cwd=$root/raddebugger/build
            flags=(-c -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"'
                   -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local $(pkg-config --cflags freetype2) -isystem "$res/include"
                   -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include)
            nostd=1
            case $1 in
                raddbg) units=(../src/raddbg/raddbg_main.c) ;;
                radbin) units=(../src/radbin/radbin_main.c) ;;
                lnk) units=(../src/linker/lnk.c) ;;
            esac ;;
    esac
    sysflags=()
    if [ $nostd = 0 ]; then
        while read -r d; do [ -n "$d" ] && sysflags+=(--sysdir "$d"); done <<< "$sys"
    fi
}

for w in $all; do
    workload "$w"
    o=$out/$w; mkdir -p "$o"
    cd "$cwd" || exit 1
    printf '%s\n' "${units[@]}" > "$o/units.list"
    # Predefines: clang's own for these flags, plus the one dynamic builtin headers test.
    "$CLANG" -dM -E -x c "${flags[@]}" /dev/null 2>/dev/null | grep -v -e '-D' > "$o/predef.h"
    # clang -dM on /dev/null already includes the command line's -D macros: keep only what a bare run has, so -D stays ppspine's.
    pf=()
    for a in "${flags[@]}"; do case $a in -D*|-I*|-c|-w) ;; *) pf+=("$a") ;; esac; done
    # -isystem takes an operand: drop both words.
    pf2=(); skip=0
    for a in "${pf[@]}"; do
        if [ $skip = 1 ]; then skip=0; elif [ "$a" = -isystem ]; then skip=1; else pf2+=("$a"); fi
    done
    "$CLANG" -dM -E -x c "${pf2[@]}" /dev/null 2>/dev/null > "$o/predef.h"
    echo '#define __FLT_EVAL_METHOD__ 0' >> "$o/predef.h"
    base=("$PPSPINE" --predef "$o/predef.h" --has "$o/has.db" "${sysflags[@]}" "${flags[@]}")
    # __has_* answers from clang, until none is unknown.
    touch "$o/has.db"
    for pass in 1 2 3; do
        rm -f "$o/has.unknown"
        "${base[@]}" --has-out "$o/has.unknown" --list "$o/units.list" > /dev/null 2> "$o/has.err"
        [ -s "$o/has.unknown" ] || break
        while read -r b op; do
            v=$(printf '#if %s(%s)\n1\n#else\n0\n#endif\n' "$b" "$op" | "$CLANG" -E -P -x c "${pf2[@]}" - 2>/dev/null | tr -d '\n ')
            echo "$b $op ${v:-0}"
        done < "$o/has.unknown" >> "$o/has.db"
    done
    case $mode in
        validate)
            bad=0; n=0
            for u in "${units[@]}"; do
                n=$((n + 1))
                "${base[@]}" --dump-macros "$o/v.macros" --dump-includes "$o/v.inc" "$u" > /dev/null 2> "$o/v.err" || { echo "$w: $u: ppspine failed: $(head -1 "$o/v.err")"; bad=$((bad + 1)); continue; }
                "$CLANG" -dM -E "${flags[@]/#-c/-E}" "$u" 2> /dev/null | sed 's/^#define //' | tr -d ' \t' | sort > "$o/v.clang.macros"
                "$CLANG" -H -E "${flags[@]/#-c/-E}" "$u" 2>&1 > /dev/null | sed -n 's/^\.\.* //p' | xargs -r -n1 realpath | sort -u > "$o/v.clang.inc"
                { tr -d ' \t' < "$o/v.macros"; } | grep -v '^__FLT_EVAL_METHOD__0$' | sort > "$o/v.m"
                xargs -r -n1 realpath < "$o/v.inc" | sort -u > "$o/v.i"
                if ! cmp -s "$o/v.m" "$o/v.clang.macros" || ! cmp -s "$o/v.i" "$o/v.clang.inc"; then
                    bad=$((bad + 1))
                    [ $bad -le 3 ] && { echo "$w: $u differs"; diff "$o/v.clang.macros" "$o/v.m" | head -6; diff "$o/v.clang.inc" "$o/v.i" | head -6; }
                fi
            done
            echo "$w: units $n  differ_from_clang $bad" | tee "$o/validate.txt" ;;
        census)
            "${base[@]}" --census --verify-digest --verify-chunks 65536 --list "$o/units.list" > "$o/census.txt" 2> "$o/census.err"
            echo "$w: exit $?  $(grep -c . "$o/census.err") stderr lines"
            "${base[@]}" --verify-chunks 4096 --list "$o/units.list" 2> /dev/null | sed -n '/digest checks/,$p' > "$o/chunks4k.txt" ;;
        bench)
            $PIN "${base[@]}" --bench 21 --list "$o/units.list" 2> "$o/bench.err" | sed -n '/== timing/,$p' > "$o/bench.txt"
            echo "$w:"; cat "$o/bench.txt" ;;
    esac
done
