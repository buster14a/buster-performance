#!/bin/bash
D=~/buster-fast-bench/drafts-claude-13zbaj
export EXCLUSIVE_OWNER=claude-13zbaj EXCLUSIVE_TITLE="Draft PR sweep: #3665 #3666" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/3666
for n in main pr3665 pr3666; do
  cd $D/$n && ~/buster-fast-bench/exclusive.sh ./build.sh --config Release > $D/build-$n.log 2>&1; echo "$n exit $?" >> $D/build.status
done
echo done >> $D/build.status
