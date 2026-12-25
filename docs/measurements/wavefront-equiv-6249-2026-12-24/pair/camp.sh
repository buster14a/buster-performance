#!/bin/bash
# camp.sh BIN SEED COUNT ROUNDS: one set of random kernels; prints the verdicts beside what running them says
S=/tmp/claude-0/s/784911910304/scratchpad; D=/dev/shm/vfz/$2; mkdir -p $D; python3 $S/t/vfz/gen.py $2 $3 $D || exit 1
Z="-march=x86-64-v4 -mavx512vbmi -mavx512vbmi2 -mavx512vpopcntdq -mavx512bitalg -mavx512vnni -mgfni -mvaes -maes -mpclmul -mvpclmulqdq"; cd $D
sed 's/^uint64_t f\([0-9]*\)(/uint64_t g\1(/' b.c > g.c
{ clang -w $Z -O0 -fno-strict-aliasing -c a.c -o a.o && clang -w $Z -mtune=znver5 -O2 -fno-strict-aliasing -c g.c -o g.o && clang -w -O1 run.c a.o g.o -o run; } 2> cc.txt && ./run $4 | sort > ran.txt || { echo "seed $2: build failed: $(grep -m1 error cc.txt)"; exit; }
$1 pair --jobs 1 --steps ${STEPS:-20000000} --all --second "$Z -mtune=znver5" a.c b.c 2> err.txt | awk -F'\t' '$3 ~ /^f[0-9]+$/ {print $3"\t"$4"\t"$5}' | sort > said.txt
join -t' ' <(sed 's/\t/ /; s/ /|/2g; s/\t/|/g' said.txt | sort) <(sort ran.txt) | awk -v s=$2 '{v=$2; gsub(/\|.*/,"",v); print v" "$3; if ((v ~ /^proved/) && $3=="differ") print "WRONG seed " s " " $0 > "/dev/stderr"; if (v=="differs" && $3=="same") print "MAYBE seed " s " " $0 > "/dev/stderr"}'
