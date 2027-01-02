#!/usr/bin/env bash
set -euo pipefail

DIR="$HOME/buster-fast-bench/7272-neon"
REPO="$DIR/repo"
BIN="$DIR/bin"
SRC_SQLITE="/home/david/buster-fast-bench/7195-neon/inputs/corpus/sqlite/sqlite3.c"
mkdir -p "$BIN" "$DIR/results"

# Activate 9700X staged Clang 23.1.4 toolchain
CLANG_DIR=$(ls -d "$HOME/.cache/buster/benchpress-clang/"*/bin | head -n 1)
export PATH="$CLANG_DIR:$PATH"
echo "=== Toolchain ==="
which clang
clang --version | head -n 2

cd "$REPO"
HOST_FLAGS=$(BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags | tr '\0' ' ')
echo "HOST_FLAGS=$HOST_FLAGS"

# Read exact buster-wf / buster-cc compile and link flags from src/buster/app/drivers.flags
WF_CFLAGS=$(awk '$1=="buster-wf" && $2=="compile" {for(i=3;i<=NF;i++) printf "%s ", $i}' src/buster/app/drivers.flags)
WF_LFLAGS=$(awk '$1=="buster-wf" && $2=="link" {for(i=3;i<=NF;i++) printf "%s ", $i}' src/buster/app/drivers.flags)
CC_CFLAGS=$(awk '$1=="buster-cc" && $2=="compile" {for(i=3;i<=NF;i++) printf "%s ", $i}' src/buster/app/drivers.flags)
CC_LFLAGS=$(awk '$1=="buster-cc" && $2=="link" {for(i=3;i<=NF;i++) printf "%s ", $i}' src/buster/app/drivers.flags)

echo "=== Building Release Zen 5 binaries ==="
clang $HOST_FLAGS $CC_CFLAGS -Isrc -c src/buster/app/cc.c -o "$BIN/wf_cc.o"
clang "$BIN/wf_cc.o" -o "$BIN/buster-cc" $CC_LFLAGS
rm -f "$BIN/wf_cc.o"

clang $HOST_FLAGS $WF_CFLAGS -Wno-unused-function -Isrc "$DIR/wf_vma_bench.c" -o "$BIN/wf_vma_bench" $WF_LFLAGS -lpthread
clang $HOST_FLAGS -O3 -fno-strict-aliasing -Wall -Wextra -Werror -Isrc "$DIR/arena_lane_vma_bench.c" -o "$BIN/arena_lane_vma_bench" -lpthread
clang -O3 -Wall -Wextra -Werror "$DIR/wf_8proc_runner.c" -o "$BIN/wf_8proc_runner"

sha256sum "$BIN/buster-cc" "$BIN/wf_vma_bench" "$BIN/arena_lane_vma_bench" "$BIN/wf_8proc_runner" "$SRC_SQLITE" > "$DIR/results/SHA256SUMS.bins"
cat "$DIR/results/SHA256SUMS.bins"

echo "=== Parity + VMA audit (8 threads / 8 procs) ==="
trap 'rm -f /dev/shm/wf7272_v_*' EXIT
"$BIN/buster-cc" -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$SRC_SQLITE" -o /dev/shm/wf7272_v_ref.o
REF_SHA=$(sha256sum /dev/shm/wf7272_v_ref.o | awk '{print $1}')
echo "REF buster-cc sqlite3.o SHA256: $REF_SHA"

{
  for m in worker-mmap preclone-packed preclone-1gib-2mib preclone-1gib-nohuge; do
    echo "=== WF VMA DUMP: $m ==="
    taskset -c 0-7 "$BIN/wf_vma_bench" --src "$SRC_SQLITE" --mode "$m" --threads 8 --out-prefix "/dev/shm/wf7272_v_${m}_w" --dump-vma
    for i in 0 1 2 3 4 5 6 7; do
      S=$(sha256sum "/dev/shm/wf7272_v_${m}_w${i}.o" | awk '{print $1}')
      if [ "$S" != "$REF_SHA" ]; then
        echo "MISMATCH $m w$i: $S != $REF_SHA" >&2
        exit 1
      fi
    done
    echo "PARITY OK: $m (8/8 == $REF_SHA)"
    rm -f /dev/shm/wf7272_v_${m}_w*.o
  done

  for m in arena-worker-nofix arena-worker-regions lane-scratch-worker worker-packed preclone-packed preclone-1gib-2mib preclone-1gib-nohuge; do
    echo "=== ARENA VMA DUMP (4096 KiB): $m ==="
    taskset -c 0-7 "$BIN/arena_lane_vma_bench" --mode "$m" --lanes 8 --touch-kb 4096 --dump-vma
  done
} | tee "$DIR/results/vma_audit.txt"

"$BIN/wf_8proc_runner" --cc "$BIN/buster-cc" --src "$SRC_SQLITE" --procs 8 --out-prefix /dev/shm/wf7272_v_p
for i in 0 1 2 3 4 5 6 7; do
  S=$(sha256sum "/dev/shm/wf7272_v_p${i}.o" | awk '{print $1}')
  if [ "$S" != "$REF_SHA" ]; then
    echo "MISMATCH 8proc w$i: $S != $REF_SHA" >&2
    exit 1
  fi
done
echo "PARITY OK: 8proc (8/8 == $REF_SHA)"
rm -f /dev/shm/wf7272_v_*
echo "BUILD AND AUDIT COMPLETE"
