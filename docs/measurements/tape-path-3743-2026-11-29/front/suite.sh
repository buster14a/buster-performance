#!/bin/bash
# suite.sh NAME FILE...: the oracle over files with the host's predefines and system directories; a line for each
# file that isn't the same, and the counts. EXTRA has more options for both sides; ORACLE_ARGS options for the oracle.
source /home/user/work/front/sysopts.sh
name=$1; shift
same=0; bail=0; differ=0; other=0; accepts=0
for f in "$@"; do
  out=$(python3 /home/user/work/front/oracle.py check --quiet $ORACLE_ARGS -- "${SYS[@]}" $EXTRA "$f" 2>&1); status=$?
  case $status in
    0) same=$((same+1));;
    2) bail=$((bail+1)); echo "$out";;
    1) differ=$((differ+1)); echo "$out";;
    4) accepts=$((accepts+1)); echo "$out";;
    *) other=$((other+1));;
  esac
done
echo "$name: same $same, bail $bail, differ $differ, both refuse $other, ACCEPTS what clang refuses $accepts"
