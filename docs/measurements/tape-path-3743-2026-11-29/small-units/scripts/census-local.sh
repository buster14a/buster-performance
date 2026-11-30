#!/bin/bash
# census-local.sh CORPUS [COMPILER]: the comparison's list for lua or musl compiled here with --tape and the two logs
# of reasons; counts by reason. Objects go to /tmp/claude-0/small-CORPUS.
c=$1; B=${2:-/home/user/buster/build/compiler}
W=/home/user/work/small; O=/tmp/claude-0/small-$c
rm -rf $O; mkdir -p $O; rm -f $W/local-tape-$c.txt $W/local-direct-$c.txt
sed -e "s|/home/david/buster-fast-bench/compare-claude-hlhm2c/tree/build/compiler|$B|" -e "s|/var/lib/buster-9700x/corpora/preprocessor-391e729af658|/home/user/corpus|g" -e "s|/home/david/buster-fast-bench/compare-claude-hlhm2c/inputs|$W/inputs|g" $W/inputs/lists/$c.buster-tape > $O/list
( cd $O && while read -r line; do BUSTER_TEST_TAPE_BAILS=$W/local-tape-$c.txt BUSTER_TEST_DIRECT_BAILS=$W/local-direct-$c.txt $line || echo "FAILED: ${line##* -c }"; done < $O/list ) > $O/out.txt 2>&1
touch $W/local-tape-$c.txt $W/local-direct-$c.txt
echo "== $c: $(wc -l < $O/list) units; failed $(grep -c '^FAILED' $O/out.txt); the tape path leaves $(wc -l < $W/local-tape-$c.txt), the direct path then leaves $(wc -l < $W/local-direct-$c.txt)"
cut -f1 $W/local-tape-$c.txt | sort | uniq -c | sort -rn | head -${TOP:-25}
