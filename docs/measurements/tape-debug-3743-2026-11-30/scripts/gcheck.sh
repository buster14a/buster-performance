#!/bin/bash
# gcheck.sh FILE [OPTIONS...]: the tape path's -g object of FILE against its plain one. Prints one line:
#   left      the plain compile left the tape path (not this check's)
#   OK        -g is the tape path's, its code is the plain object's, llvm-dwarfdump --verify has no error or warning
#   FAIL ...  anything else
B=${BUSTER:-./build/compiler}
f="$1"; shift
t=$(mktemp -d)
trap 'rm -rf "$t"' EXIT
BUSTER_TEST_TAPE_BAILS=$t/bails "$B" -c --tape -w "$@" "$f" -o $t/plain.o > $t/plain.err 2>&1
ps=$?
if [ -s $t/bails ] || [ $ps -ne 0 ]; then echo "left $f"; exit 0; fi
BUSTER_TEST_TAPE_BAILS=$t/gbails "$B" -c -g --tape -w "$@" "$f" -o $t/g.o > $t/g.err 2>&1
gs=$?
if [ -s $t/gbails ]; then echo "FAIL g-left $f: $(cut -f1 $t/gbails)"; exit 0; fi
if [ $gs -ne 0 ]; then echo "FAIL g-exit-$gs $f: $(head -1 $t/g.err)"; exit 0; fi
llvm-objcopy --strip-debug $t/plain.o $t/a.o 2>/dev/null; llvm-objcopy --strip-debug $t/g.o $t/b.o 2>/dev/null
if ! cmp -s $t/a.o $t/b.o; then echo "FAIL code-differs $f"; exit 0; fi
v=$(llvm-dwarfdump --verify $t/g.o 2>&1)
if ! echo "$v" | grep -q "No errors."; then echo "FAIL verify $f: $(echo "$v" | grep -i -m1 "error")"; exit 0; fi
if echo "$v" | grep -q "^warning:"; then echo "FAIL verify-warning $f: $(echo "$v" | grep -m1 "^warning:")"; exit 0; fi
echo "OK $f"
