#!/usr/bin/env bash
set -euo pipefail
export LC_ALL=C
ulimit -c 0
record=/workspace/c2-performance/docs/measurements/wavefront-c2-5715-2026-12-27
base=/workspace/c2-work/initial
src=/workspace/c2-src
checker=$(sha256sum "$src/build/wf_objcheck" | cut -d' ' -f1)
control=$(sha256sum "$base/controls/wf_objcheck" | cut -d' ' -f1)
for id in "$@"; do
    dest=$base/$id
    cd "$record"
    if test "$id" != base; then test -f "$dest/done"; fi
    if test "$id" = X3; then
        grep -m 1 'BUSTER_C2_UNDECLARED' "$dest/gates.log" "$dest/gate"/build*.log |head -3 || true
        continue
    fi
    "$src/build/pair" "$id" "$dest" "$checker" > "$dest/paired.tsv"
    cut -f1-9 "$dest/paired.tsv"
    cd "$dest/objects"
    rc=0
    "$base/controls/wf_objcheck" --jobs 2 --mode O0 --producer ../gate/buster-wf-cc --record ../gate-checker.jsonl @../objects.list > ../gate-checker.log 2>&1 || rc=$?
    if test "$id" = base; then test "$rc" = 0; else test "$rc" = "$(cat ../checker.rc)"; fi
    sed "s/$checker/$control/g" ../checker.jsonl |cmp - ../gate-checker.jsonl
    if test "$id" = base; then continue; fi
    unit=$(awk -v id="$id" '$1 == id {print $3}' "$record/seeds.tsv")
    ref=$base/references/$unit
    obj="$unit-wf.o"
    jq -c --arg obj "$obj" 'select(.object==$obj)' ../checker.jsonl > ../target.jsonl
    test "$(wc -l < ../target.jsonl)" -eq 1
    baseprod=$(cut -f11 "$base/base/paired.tsv")
    prod=$(cut -f11 ../paired.tsv)
    sed "s/$baseprod/$prod/g" "$base/base/checker.jsonl" |
        awk -v file="$obj" -v alt="../target.jsonl" 'index($0, "\"object\":\"" file "\""){if ((getline line < alt)!=1) exit 2; print line; next} {print}' |
        cmp - ../checker.jsonl
    rc=0
    clang -pthread "$ref/observe.o" "$obj" -lm -o ../replay/observe > ../replay/link.log 2>&1
    timeout 10 ../replay/observe > ../replay/observe.out 2>../replay/observe.err || rc=$?
    test "$rc" -le 1
    test ! -s ../replay/observe.err
    printf '%s\n' "$rc" > ../replay/observe.rc
    cat ../replay/observe.out
    if test "$id" = R4 || test "$id" = Y3; then
        rc=0
        if test "$id" = R4; then
            clang -pthread -no-pie -Wl,-Tdata=0x600000 "$ref/observe.o" "$obj" -lm -o ../replay/far > ../replay/second-link.log 2>&1 || rc=$?
        else
            clang -pthread "$ref/strong.o" "$obj" -lm -o ../replay/strong > ../replay/second-link.log 2>&1 || rc=$?
        fi
        printf '%s\n' "$rc" > ../replay/second-link.rc
        cat ../replay/second-link.log
    fi
    if test "$id" = F1 || test "$id" = Y1 || test "$id" = Y2 || test "$id" = Y4; then
        for flavor in base "$id"; do
            file=$base/$flavor/objects/$obj
            printf '%s\n' "$flavor"
            if test "$id" = F1; then
                objdump -d --disassemble=cr_int "$file" | sed -n '/<cr_int>:/,$p'
            elif test "$id" = Y2; then
                readelf -Ws "$file"|grep -E ' ac_arr$'
            else
                readelf -WS "$file" |grep -E '\] \.text '
                readelf -Ws "$file"|grep -E ' (cc_places|cc_second)$'
                objdump -d --start-address=0x34 --stop-address=0x40 "$file"|sed -n '/0000000000000034/,$p'
            fi
        done > ../replay/bounds.txt
    fi
    touch ../replay/ok
done
