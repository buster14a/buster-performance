#!/bin/bash
# One unit's line: what the full pipeline prints for it, whether the tape path writes it, and why not.
# usage: one.sh CORPUS FILE   (from main's tree; the options are flags_of CORPUS)
# Prints one tab-separated line:
#   FILE  full_status  full_bytes  full_warnings  full_errors  tape(1/0)  tape_reason  tape_status  tape_bytes  same(1/0)
#   census_reason  census_where  census_context
# full: `--no-tape -c` (the full pipeline alone). tape: the default `-c` with BUSTER_TEST_TAPE_BAILS; tape is 1 when
# its log is empty or absent, it exited 0 and its object's .comment says "buster tape". For a unit the full pipeline
# compiles silently and the tape path leaves (list 1), the census build (census.patch) runs it once more with
# BUSTER_CENSUS_BAIL_TOKENS: its first line's reason (which must be the same), and where it stopped (the front: the
# file, line and the line's text; the generator: the tokens around its position).
. "$(dirname "$0")/common.sh"
corpus=$1
file=$2
key=$(printf '%s' "$file" | md5sum | cut -c1-16)
dir=$W/work/$corpus/$key
mkdir -p $dir
unset BUSTER_NO_TAPE SOURCE_DATE_EPOCH BUSTER_TAPE BUSTER_TEST_TAPE_BAILS BUSTER_CENSUS_BAIL_TOKENS
flags=$(flags_of $corpus)

timeout 60 $MAIN --no-tape $flags -c "$file" -o $dir/full.o > $dir/full.txt 2>&1 < /dev/null
full_status=$?
full_bytes=$(stat -c %s $dir/full.txt)
full_warnings=$(grep -c ' warning: ' $dir/full.txt)
full_errors=$(grep -c ' error: ' $dir/full.txt)

rm -f $dir/tape.bails
BUSTER_TEST_TAPE_BAILS=$dir/tape.bails timeout 60 $MAIN $flags -c "$file" -o $dir/tape.o > $dir/tape.txt 2>&1 < /dev/null
tape_status=$?
tape_bytes=$(stat -c %s $dir/tape.txt)
tape=0
tape_reason=-
if [ -s $dir/tape.bails ]; then
    tape_reason=$(head -1 $dir/tape.bails | cut -f1)
elif [ $tape_status -eq 0 ] && [ -f $dir/tape.o ] && grep -q -a 'buster tape' $dir/tape.o; then
    tape=1
else
    tape_reason="(not tried, or failed)"
fi
same=0
cmp -s $dir/full.txt $dir/tape.txt && same=1

census_reason=-
census_where=-
census_context=-
if [ $tape -eq 0 ] && [ $full_status -eq 0 ] && [ $full_bytes -eq 0 ]; then
    rm -f $dir/census.tokens
    BUSTER_CENSUS_BAIL_TOKENS=$dir/census.tokens BUSTER_TEST_TAPE_BAILS=$dir/census.bails timeout 60 $CENSUS $flags -c "$file" -o $dir/census.o > /dev/null 2>&1 < /dev/null
    if [ -s $dir/census.tokens ]; then
        line=$(head -1 $dir/census.tokens)
        census_where=$(printf '%s' "$line" | cut -f1)
        census_reason=$(printf '%s' "$line" | cut -f2)
        census_context=$(printf '%s' "$line" | cut -f3- | tr '\t' '|')
    fi
fi
printf '%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\n' "$file" "$full_status" "$full_bytes" "$full_warnings" "$full_errors" "$tape" "$tape_reason" "$tape_status" "$tape_bytes" "$same" "$census_reason" "$census_where" "$census_context"
rm -rf $dir
