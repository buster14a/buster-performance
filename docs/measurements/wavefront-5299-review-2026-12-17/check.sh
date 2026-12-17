#!/usr/bin/env bash
set -euo pipefail
source <(sed '/^for variant in stock probe/,$d' run.sh)
for name in sqlite3 shell raddbg radbin lnk; do
    echo "$name"
    obj=out-$name-stock/$name.o
    run_locked readelf -Ws "$obj" >symbols
    run_locked readelf -Wr "$obj" >relocs
    awk '
        function num(x, n, j) {
            n=0
            for (j=1;j<=length(x);j++) n=n*16+index("0123456789abcdef",substr(x,j,1))-1
            return n
        }
        NR==FNR {
            if ($4=="SECTION" && $8==".text") sec=$7
            if ($5=="LOCAL" && $7==sec && $4=="FUNC") local[substr($1,1,length($1)-1)] = 1
            next
        }
        /^Relocation section/ {yes = $3 == "\047.rela.text\047"; next}
        yes && /R_X86_64_/ {
            total++
            i=num(substr($2,1,8))
            if (($3=="R_X86_64_PC32" || $3=="R_X86_64_PLT32") && (i in local)) {
                if ($3=="R_X86_64_PLT32") calls++; else addr++
                if (num($4)<=num($1)) back++
                if ($(NF-1) != "-" || $NF != "4") other++
            }
        }
        END {
            if (!sec || total<=0 || calls<=0) exit 2
            printf("text_section %d total %d plt32 %d pc32 %d at_or_before %d other_addend %d\n",sec,total,calls,addr,back,other)
        }
    ' symbols relocs
done
mkdir checked
cd checked
printf '#if 0\n#define X 1 \\\n#endif\nint bad;\n#endif\nint good;\n' >continued.c
printf '#if 0\n  \\\n  #endif\nint good;\n' >blank.c
printf '#if 0\n  \\\n  %sendif\nint good;\n' '%:' >digraph.c
printf '#if 1\n#include "close.h"\nint good;\n' >caller.c
printf '#endif\n' >close.h
printf '#if 0\n#else\n#else\n#endif\nint good;\n' >twice.c
printf '#include "dep.h"\nint x=V;\n' >dep.c
printf '#define V 3\n' >dep.h
printf '#if 0\n%%:endif\nint good;\n' >plain_digraph.c
printf '#if 0\n#endi\\\nf\nint good;\n' >split.c
printf '#if 0\n#endi\\\r\nf\nint good;\n' >split_crlf.c
for f in continued blank plain_digraph digraph split split_crlf caller twice dep; do
    for v in stock clang; do
        if [[ $v == stock ]]; then driver=$root/stock-cc; else driver=$clang; fi
        opts=()
        if [[ $f == dep ]]; then opts=(-MD -MF "$v.d"); fi
        file=$v-$f.o
        echo "case $v $f"
        rc=0
        run_locked "$driver" -std=c17 -c "$f.c" -o "$file" "${opts[@]}" || rc=$?
        echo "status $rc"
        if [[ -e $file ]]; then nm -g --defined-only "$file"; fi
        if [[ $f == dep ]]; then if [[ -f $v.d ]]; then cat "$v.d"; else echo "depfile absent"; fi; fi
    done
done
