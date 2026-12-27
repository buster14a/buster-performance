#!/usr/bin/env bash
set -euo pipefail
export LC_ALL=C
r=/workspace/c2-performance/docs/measurements/wavefront-c2-5715-2026-12-27
a=/workspace/c2-work/initial
s=/workspace/c2-src
d=/workspace/c2-performance/docs/measurements/wavefront-c2-5715-2026-12-27/runs/26024aa7f
show_instruction() {
    objdump -d --disassemble="$1" "$2" | awk '/^[ ]+[0-9a-f]+:/{print}' | grep -E "$3" |sed -E 's/[ \t]+$//'
}
show_effect() {
    local id="$1" obj="$2"
    case "$id" in
        B1) show_instruction r1 "$obj" '^ *(1c|2d|30):' ;;
        B2) show_instruction cr_int "$obj" '^ *(59|5c):' ;;
        B3) show_instruction int_name_switch "$obj" 'cmp ' ;;
        B4) readelf -rW "$obj"|grep -E '000000000000006[08] +.+R_X86_64_64 ' ;;
        B5) show_instruction int_name_switch "$obj" '^ *1358[25]:'
            readelf -Ws "$obj"|grep ' int_name_switch$'
            show_instruction int_name_conditional "$obj" '^ *1363(9|d|e):' ;;
        S1) show_instruction ap_unnamed_caller "$obj" 'push |sub .*%rsp|call ' ;;
        S2) show_instruction sg_operand "$obj" 'add .*%rsp|^ *58:|^ *83:' ;;
        F1) show_instruction cr_int "$obj" 'push |sub .*%rsp|(%eax,-|-0x.*\(%rbp\),%eax)' ;;
        F2) show_instruction ra_stack_args "$obj" '^ *(ef3|f01|f08|f0f):' ;;
        F3) show_instruction sl_realigned "$obj" '^ *(2f4|2ff|304|31f|32c|33e|341|393):' ;;
        R1|R2) readelf -rW "$obj"|grep -E '00000000000000[de]0 +.+R_X86_64_64 ' ;;
        R3) readelf -rW "$obj"|grep -E '0000000000000018 +.+R_X86_64_64 '; show_instruction lt_mixed "$obj" '^ *fb:' ;;
        R4) objdump -dr --start-address=0x35 --stop-address=0x3c "$obj" | grep -E '35:|38:' ;;
        Y1) readelf -WS "$obj"|grep -E '\] \.text '; readelf -Ws "$obj"|grep -E ' cc_places$' ;;
        Y2) readelf -Ws "$obj"|grep -E ' ac_arr$' ;;
        Y3) readelf -Ws "$obj"|grep -E ' ft_own_weak$' ;;
        Y4) readelf -Ws "$obj"|grep -E ' cc_second$'; objdump -d --start-address=0x34 --stop-address=0x40 "$obj"|grep -E '^ *3[4ef]:' ;;
    esac
}
{
    for id in $(awk 'NR>1 && $2!="control" {print $1}' "$r/seeds.tsv"); do
        if test ! -f "$a/$id/done"; then if test "$#" -gt 0; then continue; else exit 1; fi; fi
        unit=$(awk -v id="$id" '$1==id{print $3}' "$r/seeds.tsv")
        for version in base "$id"; do
            printf '%s %s %s-wf.o\n' "$id" "$version" "$unit"
            show_effect "$id" "$a/$version/objects/$unit-wf.o"
        done
    done
} | sed -E 's/[ \t]+$//' > "$d/effects.txt"
tail -17 "$d/effects.txt"
