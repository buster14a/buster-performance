#!/bin/bash
# stepp.sh NAME [ENTRY_SYMBOL]: steps the program object's import of sa/NAME (call 2760 of the reader), writes NAME-pr.*
cd /tmp/claude-0/s/088835983725/scratchpad/sa
name=$1; sym=${2:-import_object}
entry=$(nm $name | awk -v s=$sym '$3==s {print $1}')
off=$(printf '%x' $((0x$entry - 0x400000)))
./stephist --entry $off --skip 2760 --calls 1 --output $name-pr.hist -- ./$name --units 1 --functions 400 > $name-pr.out 2>&1
cat $name-pr.out
python3 attr.py $name $name-pr.hist > $name-pr.func
