#!/bin/bash
# #3479: copy_u8's layout control at znver5. harness-candshift-znver5-PAD is the candidate's object with .text aligned to
# 4 bytes and a pad of PAD bytes, which puts its copy_u8 loop (0x52 into the function) at the place in a 64-byte line
# that main's loop (0x66 into it) has at main's placements 0, 16, 32 and 48: PADs 36, 52, 4 and 20. Each round is one
# locked run of main's, the candidate's and the shifted candidate's twelve images. Usage: ./run-shift.sh ROUNDS
set -euo pipefail
cd "$(dirname "$0")"
export EXCLUSIVE_OWNER=claude-3479-k3o EXCLUSIVE_TITLE="GitHub issue #3479: matmul_f32 short calls (registers)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3479
sha256sum -c --quiet shift.sha256
mkdir -p shift
cat > shift-round.sh <<'INNER'
#!/bin/bash
set -eu
round=$1
for image in harness-main-znver5-0 harness-candshift-znver5-36 harness-cand-znver5-0 harness-main-znver5-16 harness-candshift-znver5-52 harness-cand-znver5-16 harness-main-znver5-32 harness-candshift-znver5-4 harness-cand-znver5-32 harness-main-znver5-48 harness-candshift-znver5-20 harness-cand-znver5-48; do
  taskset -c 2 ./$image all 0 > shift/$image-$round.txt
  test "$(wc -l < shift/$image-$round.txt)" -eq 25
done
INNER
chmod +x shift-round.sh
for round in $(seq 1 "$1"); do
 "$HOME/buster-fast-bench/exclusive.sh" timeout 300 ./shift-round.sh $round
 sleep 10
done
echo done > shift/DONE
