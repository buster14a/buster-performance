#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname -- "$0")"
source ./settings.sh
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
printf 'order\tvariant\tscope\tlabel\taddress\n'
while read -r order _; do
    for v in base ppnop entry9 body9 tail18 align16 align32 align64 entryfall rmxp idivsame; do
        binary=exe/lua-$v-o$order
        arch_variants=ldo
        if [[ $v == base ]]; then arch_variants='ldo lvm'; fi
        if [[ $v == rmxp || $v == idivsame ]]; then arch_variants=lvm; fi
        for f in $arch_variants; do
            if [[ $f == ldo ]]; then
                symbol=luaD_precall
                labels='luaD_precall|ccall|[.]Lbuster[.]15[.](8|20|54|69|72|81|86|95|100|109|116|149)'
            else
                symbol=luaV_execute
                labels='luaV_execute|[.]Lbuster[.]17[.](2203|2207|2221|2227|2243|2244|2247|2263)'
            fi
            name=$f
            if [[ $v != base ]]; then name=$f-$v; fi
            orig=obj/$order/$name.o
            as -L -o "$work/label.o" "asm/$order/$v/$f.s"
            cmp <(objdump -s -j .text "$orig" | tail -n +5) <(objdump -s -j .text "$work/label.o" | tail -n +5)
            before=$(nm "$orig" | awk -v sym="$symbol" '$3 == sym {print $1}')
            after=$(nm "$binary" | awk -v sym="$symbol" '$3 == sym {print $1}')
            while read -r addr _ label; do
                printf '%s\t%s\t%s\t%s\t%x\n' "$order" "$v" "$symbol" "$label" "$((16#$addr + 16#$after - 16#$before))"
            done < <(nm "$work/label.o" | awk -v labels="$labels" '$3 ~ ("^(" labels ")$") {print}')
        done
    done
done < orders.txt
