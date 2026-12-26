#!/bin/bash
# match.sh: the matched comparison of main (T, m6), #6484 (A, a3) and #6485 (H, h3), and both with #5692 (m82, i82). Two jobs wait at a time.
cd ~/buster-fast-bench/claude-6460-run || exit 1
export EXCLUSIVE_OWNER=claude-6460 EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/6485
x() { local t=$1; shift; EXCLUSIVE_TITLE="$t" ~/buster-fast-bench/exclusive.sh "$@"; }
retry() { local n; for n in 1 2 3 4 5 6; do "$@" && break; sleep 5; done; }
( for h in seeded3 plain3; do retry x "#6484 against #6485: programs, $h" ./hold-v.sh $h 2 "1 2 3 4 5 6 7 8 9 10 11 12" T A H; done; echo "programs done" >> match.state ) > match.programs.log 2>&1 &
( cd ../claude-6460-work; for k in 1 2; do retry x "#6484 against #6485: compile time, $k" ../claude-6460-run/ps6.sh 3 "sqlite3 lua33 raddbg ctest220" m6 a3 h3 m82 i82 > ../claude-6460-run/match.compile.$k.txt; done; echo "compile done" >> ../claude-6460-run/match.state ) > match.compile.log 2>&1 &
wait
