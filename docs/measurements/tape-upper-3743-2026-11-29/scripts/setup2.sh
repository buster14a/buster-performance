#!/bin/bash
# setup2.sh: the harnesses that attribute and compare: main (the product's generator at main), mainfix (main and the
# fix: the pull request's generator), nokept and nohigh (base and the fix with one of its two marks taken out).
W=$(cd "$(dirname "$0")" && pwd)
cd "$W"
rm -rf src-nokept src-nohigh src-mainfix
cp -r fix/src src-nokept && sed -i 's/const bool kept = y->kind == TAPE_VALUE_REG/const bool kept = false \&\& y->kind == TAPE_VALUE_REG/' src-nokept/buster/compiler/c_tape_expr.c
cp -r fix/src src-nohigh && sed -i 's/(kept || (op.flags \& BUSTER_TAPE_OP_HIGH_ARM) != 0)/(kept || false)/' src-nohigh/buster/compiler/c_tape_expr.c
cp -r tree/src src-mainfix && (cd src-mainfix/.. && true) && patch -s -d src-mainfix/.. -p1 --dry-run < upper.patch > /dev/null 2>&1
mkdir -p mainfix && rm -rf mainfix/src && cp -r tree/src mainfix/src && (cd mainfix && patch -s -p1 < ../upper.patch) && rm -rf src-mainfix
grep -c "kept = false" src-nokept/buster/compiler/c_tape_expr.c; grep -c "(kept || false)" src-nohigh/buster/compiler/c_tape_expr.c; grep -c "HIGH_ARM" mainfix/src/buster/compiler/c_tape_expr.c
git -C tree rev-parse --short HEAD
./mk.sh main "$W/tree/src" > /dev/null && ./mk.sh mainfix "$W/mainfix/src" > /dev/null && ./mk.sh nokept "$W/src-nokept" > /dev/null && ./mk.sh nohigh "$W/src-nohigh" > /dev/null && ls bin
