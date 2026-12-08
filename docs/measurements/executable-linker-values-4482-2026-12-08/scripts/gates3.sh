#!/bin/bash
cd ~/buster-fast-bench/4482-claude || exit 1
./linkr.sh l2 3 bs16 hs16 bs32 hs32 bs48 hs48
echo done > rf/gates3.status
