#!/bin/bash
# fx.sh DIR: (re)write each capture's functions.txt from its timing.cg
for d in "$1"/cap-*; do (cd $d && callgrind_annotate --threshold=100 timing.cg 2>/dev/null | sed -n '/Ir *file:function/,$p' | tail -n +3 | awk 'NF>=2{gsub(",","",$1); n=split($(NF-1),a,":"); print $1, a[n]}' > functions.txt); done
