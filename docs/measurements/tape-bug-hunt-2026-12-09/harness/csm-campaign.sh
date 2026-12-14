#!/bin/bash
cd /home/user/buster/build/tapehunt
C="--no-const-pointers --no-volatile-pointers"
FIX=1 OUT=$PWD/csm-c1 ./csm-frozen.sh 10000 11500 --max-funcs 4 --max-block-depth 3 --max-expr-complexity 6 --max-block-size 4 --no-volatiles $C > csm-c1.log 2>&1
FIX=1 OUT=$PWD/csm-c2 ./csm-frozen.sh 20000 21000 --max-funcs 6 --max-block-depth 3 --max-expr-complexity 8 --no-volatiles --no-bitfields $C > csm-c2.log 2>&1
FIX=1 OUT=$PWD/csm-c3 ./csm-frozen.sh 30000 31000 --max-funcs 3 --max-block-depth 2 --max-expr-complexity 4 --max-block-size 3 --bitfields --packed-struct $C > csm-c3.log 2>&1
FIX=1 OUT=$PWD/csm-c4 ./csm-frozen.sh 40000 41000 --max-funcs 3 --max-block-depth 2 --max-expr-complexity 4 --max-block-size 3 --float --no-volatiles $C > csm-c4.log 2>&1
FIX=1 OUT=$PWD/csm-c5 ./csm-frozen.sh 50000 50600 --max-funcs 8 --max-expr-complexity 12 --no-volatiles --int128 --uint128 $C > csm-c5.log 2>&1
echo finished > csm-campaign.done
