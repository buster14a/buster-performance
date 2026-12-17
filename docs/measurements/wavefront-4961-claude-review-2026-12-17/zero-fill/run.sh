#!/bin/sh
# Compile `char b[N] = { 0 };` in a function with buster-wf-cc and clang -O0, for growing N.
# Usage: run.sh BUSTER_WF_CC OUTDIR
cc_wf=$1; out=$2; mkdir -p "$out"
for n in 64 256 4096 65536 1048576 16777216 67108864; do
    printf 'void use(char *p);\nvoid f(void) { char b[%d] = { 0 }; use(b); }\n' "$n" > "$out/z$n.c"
    if "$cc_wf" -c "$out/z$n.c" -o "$out/z$n.o" 2> "$out/z$n.err"; then
        wf=$(readelf -SW "$out/z$n.o" | sed -n 's/.*\] \.text *PROGBITS *[0-9a-f]* *[0-9a-f]* *\([0-9a-f]*\).*/\1/p')
        wf=$(printf '%d' "0x$wf")
    else
        wf="failed: $(cat "$out/z$n.err")"
    fi
    clang -O0 -c "$out/z$n.c" -o "$out/c$n.o"
    cl=$(readelf -SW "$out/c$n.o" | sed -n 's/.*\] \.text *PROGBITS *[0-9a-f]* *[0-9a-f]* *\([0-9a-f]*\).*/\1/p')
    printf '%s\twf .text %s\tclang -O0 .text %d, memset calls %s\n' "$n" "$wf" "0x$cl" "$(objdump -dr "$out/c$n.o" | grep -c 'R_X86_64_PLT32.*memset')"
    rm -f "$out/z$n.o" "$out/c$n.o"
done
