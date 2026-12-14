#!/bin/bash
# step.sh NAME [ENTRY_SYMBOL]: steps the function-sections import of sa/NAME (call 2782 of the reader), writes
# NAME-fs.hist, NAME-fs.func, NAME-fs.line and NAME-fs.ann.
cd /tmp/claude-0/s/088835983725/scratchpad/sa
name=$1; sym=${2:-import_object}
entry=$(nm $name | awk -v s=$sym '$3==s {print $1}')
off=$(printf '%x' $((0x$entry - 0x400000)))
./stephist --entry $off --skip 2782 --calls 1 --output $name-fs.hist -- ./$name --units 1 --functions 400 > $name-fs.out 2>&1
cat $name-fs.out
python3 attr.py $name $name-fs.hist > $name-fs.func
python3 attr.py $name $name-fs.hist line > $name-fs.line
