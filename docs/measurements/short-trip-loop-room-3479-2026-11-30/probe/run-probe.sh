#!/bin/bash
# #3479: perf stat of single kernels at short trip counts, five variants (0 scalar, 1 main, 2 nl, 3 nopush, 4 candR),
# four matched entry residues. Each round is one locked run. Usage: ./run-probe.sh ROUNDS
set -euo pipefail
cd "$(dirname "$0")"
export EXCLUSIVE_OWNER=claude-3479-k3o EXCLUSIVE_TITLE="GitHub issue #3479: short vectorized calls (allocator)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3479
sha256sum -c --quiet images.sha256
mkdir -p results
cat > round.sh <<'INNER'
#!/bin/bash
set -eu
round=$1
for pad in 0 16 32 48; do
 for kn in "clamp_i32 8" "clamp_i32 3" "stencil3_u8 8" "rgb_to_gray 3" "rgb_to_gray 4" "matmul_f32 8" "count_eq_u8 1" "blend_u8 8"; do
  set -- $kn
  reps=20000000; [ "$1" = matmul_f32 ] && reps=200000
  for v in 0 1 2 3 4; do
   perf stat -x, -e cycles:u,instructions:u,ex_ret_brn_misp:u,de_no_dispatch_per_slot.no_ops_from_frontend:u,de_no_dispatch_per_slot.backend_stalls:u -o results/$1-$2-$v-$pad-$round.perf taskset -c 2 ./t-znver5/bench-$pad probe $1 $2 $reps $v > /dev/null
  done
 done
done
INNER
chmod +x round.sh
for round in $(seq 1 "$1"); do
 "$HOME/buster-fast-bench/exclusive.sh" timeout 300 ./round.sh $round
 sleep 5
done
echo done > results/DONE
