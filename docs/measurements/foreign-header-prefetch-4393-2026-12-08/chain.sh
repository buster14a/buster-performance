#!/bin/bash
# chain.sh: the inputs (one hold of the lock), then the gates, each turn a hold.
cd ~/buster-fast-bench/4393-claude || exit 1
export EXCLUSIVE_OWNER=claude-opus-4393 EXCLUSIVE_TITLE='#4393 link-foreign header pass: prefetch section headers' EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/4512
[ -f inputs/done ] || ~/buster-fast-bench/exclusive.sh timeout -k 5 900 ./inputs.sh > inputs.log 2>&1 || { echo inputs-failed > chain.status; exit 1; }
C="main head mains64 heads64 mains448 heads448 mains1024 heads1024 mains2560 heads2560 mainu16 headu16 mainu32 headu32 mainu48 headu48"
./gate.sh g-many-1 inputs/many.args 1 5 $C
./gate.sh g-small-1 inputs/small.args 1 5 $C
./gate.sh g-hello-1 inputs/hello.args 1 5 $C
./gate.sh g-many-8 inputs/many.args 8 5 $C
./gate.sh g-small-8 inputs/small.args 8 5 $C
echo done > chain.status
