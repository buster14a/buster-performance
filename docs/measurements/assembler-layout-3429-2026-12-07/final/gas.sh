#!/bin/bash
# gas.sh INPUT: GNU as's wall, user and system seconds on one input.
TIMEFORMAT='%R %U %S'
echo "$1 $( { time taskset -c 2 as -o rz/gas.o inputs/$1.s > /dev/null 2> rz/gas.err; } 2>&1 )" >> rz/gas.txt
