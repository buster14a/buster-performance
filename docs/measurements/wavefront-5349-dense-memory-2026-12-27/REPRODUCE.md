# Reproducing the `#5349` Dense Memory Front Measurements

## Revisions and Toolchain

- **Repository**: `buster14a/buster` (GitHub ID `1421805693`)
- **Base commit**: `5160460ab17416493582f3a9b00ae73c2e239dc5` (tree `0f9199d029259374cc48bd3c98d416347e99dc1a`)
- **Head commit**: `cb91b8f5a19057ef37af36db645d8118810fea65` (tree `d06e062c41fde839d20d3d5c44efc5ac559b9ada`)
- **Host compiler**: Clang `23.1.4` (`7a941dfb2877a0b8cf30323fefa85ad019e0b0f5`), Zen 5 flags from `BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags` and driver flags from `src/buster/app/drivers.flags`
- **Measurement host**: AMD Ryzen 7 9700X 8-Core Processor (`benchpress`, Linux, `/sys/kernel/mm/transparent_hugepage/enabled = [always]`, `defrag = [madvise]`)
- **Exclusive host lock**: every run on `benchpress` ran under `~/buster-fast-bench/exclusive.sh`, pinned to CPU 2 (`taskset -c 2`).

## 1. Official 8-Corpus 8-Pad Qualification (`wf_bench --sweep`)

```sh
clang -O2 src/buster/tools/ci/fetch-pinned.c -o build/fetch-pinned
build/fetch-pinned wavefront /tmp/wf-inputs
clang -O2 src/buster/tools/dev/bench.c -o build/wf_bench -lm

# buster-cc (8 corpora x 8 placements)
BUSTER_SWEEP_CORPORA=sqlite3,shell,lua33,musl1336,ctest220,raddbg,radbin,lnk \
  build/wf_bench --sweep build build/sweep-5349-cc /tmp/wf-inputs
build/wf_bench --sweep send build/sweep-5349-cc agy-5349-cc "5349 buster-cc sweep" "https://github.com/buster14a/buster/issues/5349"
build/wf_bench --sweep report build/sweep-5349-cc

# buster-opt (8 corpora x 8 placements)
BUSTER_SWEEP_DRIVER=buster-opt \
BUSTER_SWEEP_CORPORA=sqlite3,shell,lua33,musl1336,ctest220,raddbg,radbin,lnk \
  build/wf_bench --sweep build build/sweep-5349-opt /tmp/wf-inputs
build/wf_bench --sweep send build/sweep-5349-opt agy-5349-opt "5349 buster-opt sweep" "https://github.com/buster14a/buster/issues/5349"
build/wf_bench --sweep report build/sweep-5349-opt
```

## 2. Final-Head Fresh-Process, Dense-Header, and Native-Batch 4-Pad Verification

The screening harness [scripts/screen5349.c](scripts/screen5349.c) runs balanced Latin-square + mirror rounds with 2 private `/dev/shm` copies per arm, warmup, after-itself (`rep==1`) medians, `wait4` minor fault + peak RSS totals, and full-byte `.o` parity hashing on preflight and postflight:

```sh
clang -O2 scripts/screen5349.c -o bin/screen5349
for pad in 0 528 1584 3168; do
  EXCLUSIVE_OWNER=agy-5349 ~/buster-fast-bench/exclusive.sh \
    taskset -c 2 bin/screen5349 "$W" "/dev/shm/wf5349_final_$pad" \
    intx,hello,lvm,dense_msat,dense_hdr,lua_fresh,ctest_fresh,musl_fresh,lua_batch,ctest_batch,musl_batch 4 \
    "$W/final/base-$pad" "$W/final/head-$pad" > "raw-final/final_pad${pad}.tsv"
done
```

## 3. Whole-Core Startup, Page-Fault, Exit-Teardown, and Batch PMU Breakdown

[scripts/cw_5349.sh](scripts/cw_5349.sh) wraps `perf stat` (`cycles:u`, `cycles:k`, `instructions:u`, `instructions:k`, `page-faults`) and `perf record` call-graph bucketing (`sys:execve`, `fault`, `exit:mm`, `sys:madvise`, `sys:process_madvise`, `sys:mmap`, `sys:munmap`) on `pad=0` binaries:

```sh
EXCLUSIVE_OWNER=agy-5349 ~/buster-fast-bench/exclusive.sh bash -c '
  bash scripts/cw_5349.sh base-final "$W/final/base-0"
  bash scripts/cw_5349.sh head-final "$W/final/head-0"
'
```
