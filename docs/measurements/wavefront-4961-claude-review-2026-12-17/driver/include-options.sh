#!/bin/sh
# Include-path options that buster-wf-cc parses differently from clang (buster#5301).
# Usage: WF=/path/to/buster-wf-cc [CLANG=clang] sh include-options.sh
set -u
WF=${WF:?set WF to buster-wf-cc}
CLANG=${CLANG:-clang}
T=$(mktemp -d)
cd "$T" || exit 1
mkdir A B Q d1
echo 'int from_a;' > A/x.h
echo 'int from_b;' > B/x.h
echo 'int from_quote_time;' > Q/time.h
echo 'int from_after;' > d1/after.h
echo '#define FROM_IMACROS 1' > m.h
printf '#include <x.h>\nint marker;\n' > order.c
printf '#include <time.h>\nint marker;\n' > quote.c
printf '#include <after.h>\nint marker;\n' > after.c
printf '#ifdef FROM_IMACROS\nint with_macros;\n#else\nint without_macros;\n#endif\n' > imac.c
# Each case runs in its own empty directory, so the files it writes show up.
run()
{
    name=$1
    shift
    for cc in "$WF" "$CLANG"; do
        tag=$(basename "$cc")
        d="$T/$name.$tag"
        mkdir "$d"
        (cd "$d" && "$cc" "$@" >out.txt 2>err.txt; echo $? > rc.txt)
        syms=$(for o in "$d"/*.o; do [ -f "$o" ] && nm "$o" | awk '{print $3}'; done | tr '\n' ' ')
        files=$(ls "$d" | grep -v -E '^(out|err|rc)\.txt$' | tr '\n' ' ')
        printf '%-16s %-13s exit %s  symbols: %-28s files: %-24s %s\n' "$name" "$tag" "$(cat "$d/rc.txt")" "$syms" "$files" "$(head -c 110 "$d/err.txt" | tr '\n' ' ')"
    done
}
run isystem_then_I -c -isystem ../A -I ../B ../order.c -o order.o
run I_then_isystem -c -I ../B -isystem ../A ../order.c -o order.o
run iquote_angled -c -iquote ../Q ../quote.c -o quote.o
run idirafter -c -idirafter ../d1 ../after.c -o after.o
run idirafter_no_o -c -idirafter ../d1 ../after.c
run imacros -c -imacros ../m.h ../imac.c -o imac.o
run imacros_no_o -c -imacros ../m.h ../imac.c
run isystem_joined -c -isystem../A ../order.c -o order.o
run o_joined -c ../order.c -I ../B -oorder_joined.o
echo "buster-wf-cc sha256 $(sha256sum "$WF" | cut -d' ' -f1)"
echo "clang: $("$CLANG" --version | head -1)"
rm -rf "$T"
