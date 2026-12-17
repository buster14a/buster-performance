#!/bin/sh
# Acceptance checks for #5325. Usage: accept.sh /path/to/buster-wf-cc
CC="$1"
T=$(mktemp -d)
cd "$T" || exit 1
pass=0; fail=0
ok() { echo "PASS: $1"; pass=$((pass+1)); }
bad() { echo "FAIL: $1"; fail=$((fail+1)); }
# expect_fail NAME FILE HEADER [args]: nonzero, message names HEADER, no object at -o
expect_fail() {
    name=$1; src=$2; hdr=$3; shift 3
    rm -f out.o
    "$CC" -c "$src" -o out.o "$@" 2>err.txt; st=$?
    msg=$(cat err.txt)
    if [ $st -ne 0 ] && grep -q "$hdr" err.txt && [ ! -e out.o ]; then ok "$name: exit $st, no object, '$msg'"; else bad "$name: exit $st, obj=$( [ -e out.o ] && echo yes || echo no), '$msg'"; fi
}
# expect_ok NAME FILE SYMS [args]: exit 0 and same defined symbols as clang
expect_ok() {
    name=$1; src=$2; shift 2
    rm -f out.o ref.o
    "$CC" -c "$src" -o out.o "$@" 2>err.txt; st=$?
    clang -c "$src" -o ref.o "$@" 2>/dev/null
    a=$(nm --defined-only out.o 2>/dev/null | awk '{print $3}' | sort | tr '\n' ' ')
    b=$(nm --defined-only ref.o 2>/dev/null | awk '{print $3}' | sort | tr '\n' ' ')
    if [ $st -eq 0 ] && [ "$a" = "$b" ] && [ -n "$a" ]; then ok "$name: exit 0, symbols [$a] = clang"; else bad "$name: exit $st, ours [$a] clang [$b] $(cat err.txt)"; fi
}
printf '#include <missing.h>\nint marker;\n' > a1.c
printf '#include "missing.h"\nint marker;\n' > a2.c
expect_fail "1 angled missing" a1.c missing.h
expect_fail "1 quoted missing" a2.c missing.h
# stale object at -o
echo stale > out.o
"$CC" -c a1.c -o out.o 2>/dev/null; st=$?
if [ $st -ne 0 ] && { [ ! -e out.o ] || [ "$(cat out.o)" = stale ]; }; then ok "1 stale object: exit $st, $( [ -e out.o ] && echo untouched || echo removed)"; else bad "1 stale object: exit $st"; fi
# default output name (no -o)
rm -f a1.o; "$CC" -c a1.c 2>/dev/null; st=$?
if [ $st -ne 0 ] && [ ! -e a1.o ]; then ok "1 no -o: exit $st, no a1.o"; else bad "1 no -o: exit $st"; fi
mkdir -p gen
printf '#include "config.h"\n#ifdef HAVE_FAST_PATH\nint fast_path;\n#else\nint slow_path;\n#endif\n' > gen/u.c
expect_fail "2 generated config.h missing" gen/u.c config.h
printf '#define HAVE_FAST_PATH 1\n' > gen/config.h
expect_ok "2 generated config.h present" gen/u.c
nm out.o | grep -q ' fast_path$' && ok "2 defines fast_path" || bad "2 fast_path"
printf '#include <nonexistent_xyz.h>\nint main(void) { return 0; }\n' > probe.c
expect_fail "3 configure probe" probe.c nonexistent_xyz.h
mkdir -p d1 d2
printf '#include_next <nx.h>\nint first;\n' > d1/nx.h
printf '#include <nx.h>\nint marker;\n' > nx.c
expect_fail "4 include_next finds nothing" nx.c nx.h -Id1
printf '#if __has_include(<missing.h>)\nint has;\n#else\nint hasnt;\n#endif\n' > hi.c
expect_ok "5 __has_include(<missing.h>) else" hi.c
printf '#if 0\n#include <missing.h>\n#endif\nint skipped;\n' > sk.c
expect_ok "5 #if 0 include" sk.c
printf '#if 1\n#elif 1\n#include "missing.h"\n#else\n#include <missing.h>\n#endif\nint skipped2;\n' > sk2.c
expect_ok "5 #elif/#else skipped includes" sk2.c
printf 'int q_hdr;\n' > q.h
printf '#include "q.h"\nint use_q;\n' > fq.c
expect_ok "5 found quoted" fq.c
printf '#include <stddef.h>\n#include <stdio.h>\nsize_t found_angled;\n' > fa.c
expect_ok "5 found angled" fa.c
printf 'int second;\n' > d2/nx.h
expect_ok "5 found include_next" nx.c -Id1 -Id2
if command -v ninja >/dev/null; then
    mkdir -p nj && cd nj
    printf '#include "config.h"\n#ifdef HAVE_FAST_PATH\nint fast_path;\n#else\nint slow_path;\n#endif\n' > u.c
    cat > build.ninja <<NJ
rule gen
  command = sleep 1 && printf '#define HAVE_FAST_PATH 1\\\\n' > \$out
rule cc
  command = $CC -c \$in -o \$out
build config.h: gen
build u.o: cc u.c
build all: phony config.h u.o
default all
NJ
    ninja -j2 >nj.txt 2>&1; st=$?
    [ $st -ne 0 ] && ok "6 ninja missing edge fails first run (exit $st)" || bad "6 ninja first run exit 0"
    cd ..
else
    echo "SKIP: 6 ninja not installed"
fi
echo "passed $pass, failed $fail"
rm -rf "$T"
[ $fail -eq 0 ]
