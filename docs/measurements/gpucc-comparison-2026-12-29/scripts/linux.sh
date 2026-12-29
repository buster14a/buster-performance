#!/bin/bash
R=$(cd "$(dirname "$0")" && pwd); cd $R; mkdir -p out; for a in cc opt; do python3 -I linux.py $a 8 in/linux-6.12.6 in/lin_cmds.tsv out/lin_$a.txt; done; bash ./linopts.sh in/lin_opts.tsv > out/lin_opts.txt; grep -c REFUSED out/lin_opts.txt
