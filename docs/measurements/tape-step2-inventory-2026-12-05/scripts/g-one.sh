#!/bin/bash
# One unit the tape path writes without -g: does it write it with -g too?
# usage: g-one.sh CORPUS FILE   (from main's tree; the options are flags_of CORPUS)
# Prints one tab-separated line:  FILE  g_tape(1/0)  g_reason  g_status  g_bytes  debug_info(1/0)
# The command is the default -c with `-g --tape` (the path takes -g only where --tape asks, #3810) and
# BUSTER_TEST_TAPE_BAILS; g_tape is 1 when the log is empty or absent, it exited 0 and the object's .comment says
# "buster tape". debug_info is 1 when the object has a .debug_info section.
. "$(dirname "$0")/common.sh"
corpus=$1
file=$2
key=$(printf '%s' "$file" | md5sum | cut -c1-16)
dir=$W/work/g-$corpus/$key
mkdir -p $dir
unset BUSTER_NO_TAPE SOURCE_DATE_EPOCH BUSTER_TAPE BUSTER_TEST_TAPE_BAILS BUSTER_CENSUS_BAIL_TOKENS
flags=$(flags_of $corpus)
rm -f $dir/g.bails
BUSTER_TEST_TAPE_BAILS=$dir/g.bails timeout 60 $MAIN $flags -c -g --tape "$file" -o $dir/g.o > $dir/g.txt 2>&1 < /dev/null
g_status=$?
g_bytes=$(stat -c %s $dir/g.txt)
g_tape=0
g_reason=-
if [ -s $dir/g.bails ]; then
    g_reason=$(head -1 $dir/g.bails | cut -f1)
elif [ $g_status -eq 0 ] && [ -f $dir/g.o ] && grep -q -a 'buster tape' $dir/g.o; then
    g_tape=1
else
    g_reason="(not tried, or failed)"
fi
debug_info=0
[ -f $dir/g.o ] && readelf -S -W $dir/g.o 2>/dev/null | grep -q ' \.debug_info ' && debug_info=1
printf '%s\t%s\t%s\t%s\t%s\t%s\n' "$file" "$g_tape" "$g_reason" "$g_status" "$g_bytes" "$debug_info"
rm -rf $dir
