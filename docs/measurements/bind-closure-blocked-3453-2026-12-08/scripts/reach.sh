#!/bin/bash
# reach.sh: for every C file under buster's tests/, the global names it defines that a member of libc.a, libgcc.a or
# libgcc_eh.a defines too (the closure's "blocked" names when the file is a static link's program). gcc -c -w each;
# a file that doesn't compile alone is counted as such. Output: reach.txt (count, file, names), reach.summary.
S=/tmp/claude-0/s/088835983725/scratchpad/closure
cd /home/user/buster || exit 1
{ nm -g --defined-only /usr/lib/x86_64-linux-gnu/libc.a /usr/lib/gcc/x86_64-linux-gnu/13/libgcc.a /usr/lib/gcc/x86_64-linux-gnu/13/libgcc_eh.a 2>/dev/null | awk 'NF==3 {print $3}' | sort -u; } > $S/archive.names
: > $S/reach.txt; failed=0; total=0
while read -r f; do
    total=$((total+1))
    if gcc -c -w -o $S/unit.o "$f" 2>/dev/null; then
        names=$(nm -g --defined-only $S/unit.o | awk '{print $3}' | sort -u | comm -12 - $S/archive.names | tr '\n' ' ')
        echo "$(echo $names | wc -w) $f $names" >> $S/reach.txt
    else
        failed=$((failed+1))
    fi
done < <(find tests -name '*.c' | sort)
{ echo "files $total, not compiled alone $failed"; awk '{print $1}' $S/reach.txt | sort -n | uniq -c; } > $S/reach.summary
