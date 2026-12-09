#!/bin/bash
f=$1; d=$(mktemp -d ${TMPDIR:-/tmp}/as.XXXXXX)
ASAN_OPTIONS=detect_leaks=0 UBSAN_OPTIONS=print_stacktrace=1 timeout 120 /home/user/buster/build/tapehunt/compiler-asan -c -w "$f" -o $d/o.o > $d/err 2>&1; rc=$?
if grep -q -E "AddressSanitizer|runtime error|SUMMARY|out of bounds" $d/err || [ $rc -ge 124 ]; then echo "ASAN rc=$rc $f :: $(grep -m1 -E 'ERROR: AddressSanitizer|runtime error|SUMMARY|out of bounds' $d/err | cut -c1-220)"; fi
rm -rf $d
