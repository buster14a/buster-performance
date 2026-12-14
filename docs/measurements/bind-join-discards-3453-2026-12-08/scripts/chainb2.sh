#!/bin/bash
cd ~/buster-fast-bench/3453-claude-epic
mkdir -p bind; cp evj.py bind/
./evj.sh 1 bb4 bh5 > evj1.log 2>&1
./evj.sh 2 bb4 bh5 > evj2.log 2>&1
./evb.sh bb4 bh5 > evb.log 2>&1
echo done > chainb2.status
