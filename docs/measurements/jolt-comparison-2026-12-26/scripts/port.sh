#!/bin/bash
# Jolt's compiler on Linux, from a clean clone, and the check that the port is faithful.
#
#   port.sh DIRECTORY        needs git, clang 23 and perl; the emulator check needs python3 with unicorn and capstone
#
# 1. jt2c is built on jolt's own lexer and parser, with the two changes below, and prints selfhost/jolt.jt as C.
# 2. clang builds that C with darwin.c. The result must write the published release byte for byte.
# 3. That release, a macOS arm64 executable, runs under mac_run.py and must rebuild itself.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd); mkdir -p "$1"; cd "$1"
commit=ea44825 published=6adc8293daf08f7fb445f61098aea772fa2334dcf22c749ed2b9d79754ac7d9e
[ -d jolt ] || git clone -q https://github.com/isthisben/jolt jolt
git -C jolt checkout -q $commit
mkdir -p port gen; cp jolt/src/{core.c,lex.c,parse.c,jolt.h} port/
# The headers refuse any host but a Mac, and a cast that the programmer wrote has to be told from an implied one.
perl -0pi -e 's/#if !defined\(__APPLE__\).*?#endif\n//s' port/jolt.h
perl -0pi -e 's/(\(integer\(from\) && pointer\(to\)\)\)\n\s*)return unary\(p, E_CAST, e->pos, to, e\);/$1\{ Expr *written = unary(p, E_CAST, e->pos, to, e); written->op = 1; return written; }/' port/parse.c
grep -q 'written->op = 1' port/parse.c
clang -std=c11 -O2 -Wall -Wextra -Wno-unused-parameter -Iport "$here/jt2c.c" port/{core,lex,parse}.c -o jt2c
./jt2c jolt/selfhost/jolt.jt > gen/jolt.c
own="-std=gnu17 -fwrapv -fno-strict-aliasing -w"
clang $own -O3 gen/jolt.c "$here/darwin.c" -static -o jolt-linux
clang $own -O1 -fsanitize=address,undefined -fno-sanitize-recover=undefined gen/jolt.c "$here/darwin.c" -o jolt-san
for build in ./jolt-linux ./jolt-san; do
    ASAN_OPTIONS=detect_leaks=0 $build build jolt/selfhost/jolt.jt -o release
    echo "$published  release" | sha256sum -c -
done
if python3 -c 'import unicorn, capstone' 2>/dev/null; then
    python3 "$here/mac_run.py" release -- jolt build jolt/selfhost/jolt.jt -o rebuilt
    echo "$published  rebuilt" | sha256sum -c -
fi
clang -O2 -Wall "$here/replicate.c" -o replicate
for n in 1 10 100; do ./replicate jolt/selfhost/jolt.jt $n > gen/x$n.jt; ./jt2c gen/x$n.jt > gen/x$n.c; done
sha256sum gen/jolt.c gen/x*
