#!/bin/bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Collect static host metadata, libc/ld/fault-child hashes and targeted disassembly,
# and ELF section/symbol tables for all 4 frozen binaries (t6p/t6s at pads 0 and 1056),
# verifying static layout invariants against f9debacd24 audit.tsv.
# Must run inside scripts/hold (under exclusive.sh on CPU 2) from the 53-byte stage.
set -euo pipefail
export LC_ALL=C SOURCE_DATE_EPOCH=1700000000

test "$BUSTER_9700X_HELD" = 1
test "$(printf %s "$PWD" | wc -c)" = 53
(cd bins && sha256sum --quiet -c ../trace-pins/target-images.sha256)
sha256sum --quiet -c probes.sha256 -c sources.sha256
(cd lists && sha256sum --quiet -c ../lists.sha256)

mkdir -p host_info elf disasm

{
    echo "uname=$(uname -a)"
    echo "glibc=$(getconf GNU_LIBC_VERSION)"
    echo "perf=$(perf --version)"
    echo "pagesize=$(getconf PAGESIZE)"
    echo "randomize_va_space=$(cat /proc/sys/kernel/randomize_va_space)"
    echo "perf_event_paranoid=$(cat /proc/sys/kernel/perf_event_paranoid)"
    echo "kptr_restrict=$(cat /proc/sys/kernel/kptr_restrict)"
    if [[ -r /sys/kernel/debug/fault_around_bytes ]]; then
        echo "fault_around_bytes=$(cat /sys/kernel/debug/fault_around_bytes)"
    else
        echo "fault_around_bytes=unreadable_nonroot"
    fi
    sha256sum /usr/lib/libc.so.6 /usr/lib/ld-linux-x86-64.so.2 tools/fault-child
    pacman -Q glibc linux-lts 2>/dev/null || true
} > host_info/env.txt

readelf -lWS /usr/lib/libc.so.6 > host_info/libc.readelf.txt
readelf -lWS /usr/lib/ld-linux-x86-64.so.2 > host_info/ld.readelf.txt
readelf -lWS tools/fault-child > host_info/fault-child.readelf.txt

execve_addr=$(nm -D --defined-only /usr/lib/libc.so.6 | awk '!found && $3 ~ /^execve(@|@@|$)/ { print $1; found=1 }')
echo "execve_addr=0x${execve_addr:-unknown}" >> host_info/env.txt
if [[ -n "$execve_addr" ]]; then
    start=$(( 0x$execve_addr - 0x80 ))
    stop=$(( 0x$execve_addr + 0xc0 ))
    objdump -d -M intel --start-address="$start" --stop-address="$stop" /usr/lib/libc.so.6 > disasm/libc.disasm.execve.txt
fi
objdump -d -M intel --start-address=0x1206a0 --stop-address=0x1207c0 /usr/lib/libc.so.6 > disasm/libc.disasm.clone.txt

# Dump deterministic ELF section and symbol tables for all 4 frozen compiler executables
for arm in t6p t6s; do
    for pad in 0 1056; do
        bin="bins/$arm/p$pad/buster-cc"
        readelf -WS "$bin" | sed -nE 's/^ *\[ *[0-9]+\] +//p' | awk '
            BEGIN { OFS="\t"; print "section","vaddr","file_off","size","flags" }
            $7 ~ /A/ { print $1,$3,$4,$5,$7 }
        ' > "elf/$arm-p$pad.sections.tsv"

        nm -nS --defined-only "$bin" | awk '
            BEGIN { OFS="\t" }
            NF==4 && $3 ~ /^[BDRTVWbdrtvw]$/ { print $1,$2,$3,$4 }
        ' | sort -t$'\t' -k1,1 -k2,2r -k4,4 | (printf 'addr\tsize\ttype\tname\n'; cat) > "elf/$arm-p$pad.symbols.tsv"
    done
done

# Verify static ELF layout against f9debacd24 trace-pins/audit-disputed.tsv
for pad in 0 1056; do
    for arm in t6p t6s; do
        sec="elf/$arm-p$pad.sections.tsv"
        sym="elf/$arm-p$pad.symbols.tsv"
        text_vaddr=$(awk -F'\t' '$1==".text" { sub(/^0+/,"",$2); print $2 }' "$sec")
        driver_addr=$(awk -F'\t' '$4=="wf_opt_driver_main" { sub(/^0+/,"",$1); print $1; exit }' "$sym")
        exp_text=$(awk -F'\t' -v p="$pad" -v a="$arm" 'NR>1 && $1==p && $2==a { print $3 }' trace-pins/audit-disputed.tsv)
        exp_drv=$(awk -F'\t' -v p="$pad" -v a="$arm" 'NR>1 && $1==p && $2==a { print $4 }' trace-pins/audit-disputed.tsv)
        exp_sha=$(awk -F'\t' -v p="$pad" -v a="$arm" 'NR>1 && $1==p && $2==a { print $14 }' trace-pins/audit-disputed.tsv)
        test "$text_vaddr" = "$exp_text"
        test "$driver_addr" = "$exp_drv"

        got_sha=$(awk -F'\t' 'NR>1 && ($3=="T" || $3=="t") { print $4, substr($1,11), substr($2,9) }' "$sym" | sort | awk -v base="$text_vaddr" -v limit="$driver_addr" '
            function hex(s,   i,v) {
                v = 0
                for (i = 1; i <= length(s); i++) v = v * 16 + index("0123456789abcdef", substr(s,i,1)) - 1
                return v
            }
            hex($2) >= hex(base) && hex($2) < hex(limit) {
                print $1, hex($2) - hex(base), $3
            }
        ' | sha256sum | cut -c1-64)
        test "$got_sha" = "$exp_sha"
        echo "static_audit_ok arm=$arm pad=$pad text=0x$text_vaddr driver=0x$driver_addr direct_offsets_sha256=$got_sha"
    done
done

echo "HOST_INFO_OK"
