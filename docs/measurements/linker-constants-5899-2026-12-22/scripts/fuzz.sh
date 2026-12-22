#!/bin/bash
# fuzz.sh: rounds of fuzz.py, three at a time, with ld-final
cd /home/user/buster/build/5899; B=--merge-strings,--dedup-unwind
run() { python3 fuzz.py $PWD/ld-final $1 $2 $3 55; }
( run self --merge-strings 201; run self $B,--incremental 202; run synth_o $B 203; run self $B,--gc-sections 204 ) > c1.log 2>&1 &
( run self $B,--lanes=1 211; run synthcpp_g --merge-strings 212; run self $B 213; run self --merge-strings,--incremental 214 ) > c2.log 2>&1 &
( run self $B 221; run self --merge-strings,--lanes=1 222; run synth_g $B,--incremental 223; run synthcpp_o $B 224 ) > c3.log 2>&1 &
wait; cat c?.log | cut -c1-460
