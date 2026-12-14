#!/bin/bash
# stepe.sh NAME: steps the second end-to-end runtime_import_static of sa/NAME (call 25 of runtime_import_kind), writes NAME-ee.*
cd /tmp/claude-0/s/088835983725/scratchpad/sa
name=$1
entry=$(nm $name | awk '$3=="runtime_import_kind" {print $1}')
off=$(printf '%x' $((0x$entry - 0x400000)))
./stephist --entry $off --skip 25 --calls 1 --output $name-ee.hist -- ./$name --units 1 --functions 400 > $name-ee.out 2>&1
tail -3 $name-ee.out
python3 attr.py $name $name-ee.hist > $name-ee.func
