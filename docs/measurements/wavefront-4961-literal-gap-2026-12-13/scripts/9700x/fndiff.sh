#!/usr/bin/env bash
# usage: fndiff.sh A.o B.o -- functions whose instructions differ (addresses and immediates masked)
norm() { objdump -d --no-show-raw-insn "$1" | awk '/^[0-9a-f]+ <.*>:$/ {name=$2} /^ / {sub(/^ *[0-9a-f]+:\t/, ""); gsub(/[0-9a-f]+ <[^>]*>/, "X"); print name " " $0}'; }
norm "$1" > /dev/shm/claude4961.fa; norm "$2" > /dev/shm/claude4961.fb
echo "functions: $(cut -d' ' -f1 /dev/shm/claude4961.fa | uniq | wc -l) vs $(cut -d' ' -f1 /dev/shm/claude4961.fb | uniq | wc -l)"
diff /dev/shm/claude4961.fa /dev/shm/claude4961.fb | grep '^[<>]' | awk '{print $2}' | sort | uniq -c | sort -rn | head -${3:-40}
rm -f /dev/shm/claude4961.fa /dev/shm/claude4961.fb
