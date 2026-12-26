#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Fresh-process CLI, lifetime and output checks. No timings.
set -euo pipefail
export ASAN_OPTIONS=detect_leaks=0:abort_on_error=1 UBSAN_OPTIONS=halt_on_error=1
ulimit -s 65536
here=$PWD
mkdir -p testout tests
cd "$(mktemp -d "$here/testout/borrow-XXXXXX")"
printf '%s\n' '#define NEXT(z) ((z)+1)' >pre.h
cat >a.c <<'EOF'
#ifndef X_ARG
#error need X_ARG
#endif
#ifdef Z_ARG
#error wrong Z_ARG
#endif
const char *where = __FILE__;
int main(void)
{
    return NEXT(X_ARG) - 43;
}
EOF
printf '%s\n' 'int second(void){ return __LINE__; }' >b.c
printf '%s\n' 'int x(void){ return (42 * ); }' >bad.c
: >empty.c
printf '%s\n' '#buster-wf-manifest-v1' 'job first' 'src a.c' 'obj a.o' 'dep a.d' 'target a.o' >one
cp one both
printf '%s\n' 'job second' 'src b.c' 'obj b.o' 'dep b.d' 'target b.o' >>both
cp both broken
printf '%s\n' 'job fail' 'src bad.c' 'obj bad.o' 'dep bad.d' 'target bad.o' 'job skip' 'src b.c' 'obj skip.o' 'dep skip.d' 'target skip.o' >>broken
mkfifo port.c
lengths=(4095 4096 4097 8191 8192 8193 12287 12288 12289 16383 16384 16385 65535 65536 65537 1048575 1048576 1048577)
for n in "${lengths[@]}"; do
    size=$(wc -c <a.c)
    # Force parsing past any false end of input. The first 8 KiB have no complete declaration on the pipe.
    { printf '%*s' "$((n - size))" ''; cat a.c; } >s$n.c
done
printf 'case\texit\tstdout_B\tstderr_B\tobject_or_report_B\tdigest\tchecks\n' >"$here/tests/borrow-cli.tsv"
compilers=(bin/{buster-wf-cc,folio,sleeve,region,weave,berth,separate,adrift} san/{region,weave,berth})
for scenario in stdin dash short full pipe empty bad dir missing missinginclude one both broken "${lengths[@]}"; do
    opts=(-w -nostdinc -include pre.h -DX_ARG=42 -UZ_ARG -c)
    path=unit.o
    expect=0
    source=a.c
    case "$scenario" in
        stdin) source=/dev/stdin;;
        dash) source=-; expect=1;;
        short|full|pipe) source=port.c;;
        empty) source=empty.c;;
        bad) source=bad.c; expect=1;;
        dir) source=nowhere.c; mkdir nowhere.c; expect=1;;
        missing) source=missing.c; expect=1;;
        missinginclude) opts+=(-include absent.h); expect=1;;
        one|both|broken)
            opts+=(--manifest "$scenario" --manifest-report report)
            path=report
            if test "$scenario" = broken; then expect=1; fi;;
        *) source=s$scenario.c;;
    esac
    if test "$path" = unit.o; then opts+=("$source" -o unit.o -MD -MF unit.d); fi
    for cc in "${compilers[@]}"; do
        for output in a.o a.d b.o b.d bad.o bad.d skip.o skip.d unit.o unit.d report; do
            printf '%s\n' stale >"$output"
        done
        if test "$source" = port.c; then
            input=a.c
            if test "$scenario" = full; then input=s8192.c; fi
            if test "$scenario" = pipe; then input=s65537.c; fi
            cat "$input" >port.c &
            writer=$!
        fi
        status=0
        (exec -a buster-wf-cc "$here/$cc" "${opts[@]}") <a.c >stdout 2>stderr || status=$?
        if test "$source" = port.c; then wait "$writer"; fi
        if test "$status" != "$expect"; then
            echo "$cc $scenario $status (expected $expect)" >&2
            cat stderr >&2
            exit 1
        fi
        sha256sum stdout stderr *.o *.d report >list
        if test "$cc" = bin/buster-wf-cc; then
            cp list baseline
            n=0
            bytes=0
            if test -f "$path"; then bytes=$(stat -c%s "$path"); fi
            if test "$status" = 0 && test "$scenario" != empty; then
                main=unit.o
                if test "$path" = report; then main=a.o; fi
                gcc -no-pie "$main" -o executable
                ./executable
            fi
        else
            diff -u baseline list
            ((n+=1))
        fi
    done
    printf '%s\t%s\t%s\t%s\t%s\t%s\t%s\n' "$scenario" "$status" "$(stat -c%s stdout)" "$(stat -c%s stderr)" "$bytes" "$(sha256sum baseline | cut -d' ' -f1)" "$n" >>"$here/tests/borrow-cli.tsv"
done
