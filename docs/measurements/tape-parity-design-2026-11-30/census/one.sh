#!/bin/bash
# One unit's census line: which path writes it and what each prints.
# usage: one.sh COMPILER WORK FILE [extra options...]
# Prints one tab-separated line:
#   FILE  full_status  full_bytes  full_warnings  full_errors  direct(1/0)  direct_reason  tape(1/0)  tape_reason  tape_status  tape_bytes  same_output(1/0)
compiler=$1
work=$2
file=$3
shift 3
key=$(printf '%s' "$file" | md5sum | cut -c1-16)
dir="$work/$key"
mkdir -p "$dir"
unset BUSTER_NO_DIRECT SOURCE_DATE_EPOCH BUSTER_TAPE BUSTER_TEST_DIRECT_BAILS BUSTER_TEST_TAPE_BAILS

timeout 120 "$compiler" --no-direct -c "$file" "$@" -o "$dir/full.o" > "$dir/full.txt" 2>&1 < /dev/null
full_status=$?
full_bytes=$(stat -c %s "$dir/full.txt")
full_warnings=$(grep -c ' warning: ' "$dir/full.txt")
full_errors=$(grep -c ' error: ' "$dir/full.txt")

BUSTER_TEST_DIRECT_BAILS="$dir/direct.bails" timeout 120 "$compiler" -c "$file" "$@" -o "$dir/direct.o" > "$dir/direct.txt" 2>&1 < /dev/null
direct_status=$?
direct=0
direct_reason=-
if [ -s "$dir/direct.bails" ]; then
    direct_reason=$(head -1 "$dir/direct.bails" | cut -f1)
elif [ $direct_status -eq 0 ] && [ -f "$dir/direct.o" ]; then
    direct=1
fi

BUSTER_TEST_TAPE_BAILS="$dir/tape.bails" timeout 120 "$compiler" --tape -c "$file" "$@" -o "$dir/tape.o" > "$dir/tape.txt" 2>&1 < /dev/null
tape_status=$?
tape_bytes=$(stat -c %s "$dir/tape.txt")
tape=0
tape_reason=-
if [ -s "$dir/tape.bails" ]; then
    tape_reason=$(head -1 "$dir/tape.bails" | cut -f1)
elif [ $tape_status -eq 0 ] && [ -f "$dir/tape.o" ] && grep -q -a 'buster tape' "$dir/tape.o"; then
    tape=1
else
    tape_reason="(not offered or failed)"
fi
same=0
cmp -s "$dir/full.txt" "$dir/tape.txt" && same=1
printf '%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\n' "$file" "$full_status" "$full_bytes" "$full_warnings" "$full_errors" "$direct" "$direct_reason" "$tape" "$tape_reason" "$tape_status" "$tape_bytes" "$same"
rm -f "$dir/full.o" "$dir/direct.o" "$dir/tape.o"
