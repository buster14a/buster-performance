#!/bin/bash
# Single-error cases for the interpreter. Check each reason, including the
# 257th member of each independent bank and the first over-wide statement.
set -euo pipefail
export LC_ALL=C
mkdir -p negative
n=0
reject() {
    n=$((n+1))
    printf '%s\n' "$2" > "negative/$n.bbb"
    status=0
    ./reference "negative/$n.bbb" 1 > "negative/$n.out" 2> "negative/$n.err" || status=$?
    test "$status" -eq 2
    grep -F "$1" "negative/$n.err"
}
reject 'duplicate binding' 'code f : fn (x: u8, x: u16) {}'
reject 'unknown binding' 'code f : fn () s32 { return a; }'
reject 'type mismatch' 'code f : fn (x: u8, y: u16) u8 { return x + y; }'
reject 'type mismatch' 'code f : fn (a: [..u32]u8, i: s32) u8 { return a[i]; }'
reject 'type mismatch' 'code f : fn (a: u32) { if (a) {} }'
reject 'literal type' 'code f : fn () bool { return 7; }'
reject 'read only' 'code f : fn (x: [..u32]u8) { x[0] = 4; }'
reject 'not writable' 'code f : fn (x: mut [..u32]u8) { x.count = 4; }'
reject 'float operator' 'code f : fn (x: f32, y: f32) f32 { return x % y; }'
reject 'bool operator' 'code f : fn (x: bool, y: bool) bool { return x + y; }'
reject 'untyped zero' 'code f : fn () { data x = zero; }'
reject 'chained comparison' 'code f : fn (x: u8) bool { return x < 5 < 10; }'
reject 'mixed logical' 'code f : fn (x: bool) bool { return x and true or x; }'
reject 'loop control' 'code f : fn () { break; }'
reject 'nonexhaustive' 'code f : fn (x: u8) { switch (x) { 0 => {} } }'
reject 'duplicate case' 'code f : fn (x: u8) { switch (x) { 0, 0 => {} else => {} } }'
reject 'duplicate field' 'type R = struct { x: u8, x: u32, }'
reject 'return type' 'code f : fn () s32 { return; }'
reject 'missing declaration' 'code f : fn () u32 { return g(); }'
reject 'arguments' 'code f : fn (a:u8,b:u8,c:u8,d:u8,e:u8,f:u8,g:u8,h:u8,i:u8) {}'
reject 'two statements' 'code f : fn () { data x = 0; x = 1; }'
reject 'statement limit' "code f : fn () s32 { return $(printf '1 + %.0s' {1..31})1; }"
reject 'dictionary limit' "$(printf 'code f : fn () {\n';printf 'data a%d = 0;\n' {0..256};echo '}')"
reject 'dictionary limit' "$(printf 'code f : fn () {\ndata a = 0;\n';printf 'a = %d;\n' {1..256};echo '}')"
reject 'dictionary limit' "$(printf 'type R = struct {\n';printf 'a%d: u32,\n' {0..256};printf '}\ncode f : fn (a:mut R) {\n';printf 'a.a%d = 0;\n' {0..256};echo '}')"
echo "$n refusals"
