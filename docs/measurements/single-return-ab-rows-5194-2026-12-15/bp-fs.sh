#!/bin/bash
set -u
D=~/buster-fast-bench/5194-claude
export EXCLUSIVE_OWNER=claude-5194 EXCLUSIVE_TITLE="5194: single-return A/B slowdowns" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5194
cd $D || exit 1
mkdir -p bin out2
cp compiler-main compiler-pr compiler-fix bin/
for s in 16 32 48 64; do cp shifts-main-x86_64_disassembler_benchmark/compiler-$s bin/compiler-main-dis$s; cp shifts-pr-x86_64_disassembler_benchmark/compiler-$s bin/compiler-pr-dis$s; done
for s in 16 32; do cp s-main_unit_executable/compiler-$s bin/compiler-main-exe$s; done
chmod +x bin/*
for b in bin/*; do $b test-x86-disassembler > /dev/null 2>&1 || { echo "$b broken"; exit 1; }; done
dis=()
fs=(main pr fix main-exe16 main-exe32)
asm=()
rot() { local r=$1; shift; local a=("$@"); local n=${#a[@]}; for ((i=0;i<n;i++)); do echo ${a[$(( (i + r) % n ))]}; done; }
mkdir -p /dev/shm/5194-main /dev/shm/5194-pr /dev/shm/5194-fix /dev/shm/5194-main-exe16 /dev/shm/5194-main-exe32
for r in 1 2 3 4 5 6 7; do
  for v in $(rot $r "${dis[@]}"); do
    ~/buster-fast-bench/exclusive.sh taskset -c 2 bin/compiler-$v benchmark-x86-disassembler > out/dis-$v-$r.txt 2>out/dis-$v-$r.err || echo "fail dis $v $r"
  done
  for v in $(rot $r "${fs[@]}"); do
    ~/buster-fast-bench/exclusive.sh bash -c "taskset -c 2 bin/compiler-$v benchmark-foreign-strings --counts 4096 --only tie --directory /dev/shm/5194-$v && taskset -c 2 bin/compiler-$v benchmark-foreign-strings --counts 4096 --only suffix --directory /dev/shm/5194-$v" > out2/fs-$v-$r.txt 2>out2/fs-$v-$r.err || echo "fail fs $v $r"
  done
  for v in $(rot $r "${asm[@]}"); do
    ~/buster-fast-bench/exclusive.sh taskset -c 2 bin/compiler-$v benchmark-assembler > out/asm-$v-$r.txt 2>out/asm-$v-$r.err || echo "fail asm $v $r"
  done
  echo "round $r"
done
rm -rf /dev/shm/5194-*
echo done
