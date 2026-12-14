#!/usr/bin/env bash
# run-all.sh: measure.sh over every list, about 2.5 s a run.
cd ~/buster-fast-bench/4037-claude-nbbocz
./measure.sh sweep/rad list-rad.txt 24 base p37 p38 both
./measure.sh sweep/sqlite list-sqlite.txt 190 base p37 p38 both
./measure.sh sweep/lua list-lua.txt 64 base p37 p38 both
./measure.sh sweep/string list-string.txt 120 base p37 p38 both
./measure.sh sweep/sum list-sum.txt 7000 base p37 p38 both
echo all done
