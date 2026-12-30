#!/bin/bash
# make.sh SOURCE: the trial's tree from SOURCE's working tree: the list, the move, and the changes by hand
M=/work; cd $1 || exit 1
git -C $M/tree checkout -q --detach $(git rev-parse HEAD) -f && git -C $M/tree reset -q --hard && git -C $M/tree clean -fdq src
python3 -I $M/names.py $1 $M $1/build/restructure $M/linker.names > $M/names.out || exit 1
$1/build/restructure --names $M/linker.names apply --staged $M/tree > $M/apply.out 2>&1; s=$?; grep -v "^dropped" $M/apply.out | head -${2:-20}; [ $s = 0 ] && python3 -I $M/hand.py $M/tree
