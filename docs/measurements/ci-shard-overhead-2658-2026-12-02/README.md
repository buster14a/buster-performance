# Hosted shard 1 overhead and scheduling

The active tables did not reserve time for shard 1’s once-only checks. `costs collect` excluded drawn jobs because the old measurement used the entire job and included the collector and product handoff. The collector now measures from the start of the post-product vector-kernel check to the successful suite record, then subtracts the inventory step. The existing shard scheduler uses the CPU-normalized difference between shard 1 and the other shards. [Issue #2658](https://github.com/buster14a/buster/issues/2658) · [PR #3972](https://github.com/buster14a/buster/pull/3972)

## Observed merge-queue baseline

Wall time runs from the first job start to the last job end. Runner-minutes sum non-skipped job durations and round up per job in the last column. A vector sanitizer item was the last test producer in each run.

| Run | Wall time | Job-minutes | Rounded runner-minutes |
| --- | ---: | ---: | ---: |
| [46885088532](https://github.com/buster14a/buster/actions/runs/46885088532) | 23:46 | 383.42 | 435 |
| [46891921809](https://github.com/buster14a/buster/actions/runs/46891921809) | 23:28 | 363.68 | 416 |
| [46907291942](https://github.com/buster14a/buster/actions/runs/46907291942) | 23:11 | 380.87 | 428 |
| [46923380794](https://github.com/buster14a/buster/actions/runs/46923380794) | 23:03 | 367.63 | 422 |
| [46926665662](https://github.com/buster14a/buster/actions/runs/46926665662) | 22:07 | 374.78 | 424 |

## Held-out replay

The first three candidates supplied 60 suite logs for the five active tables. The last two supplied 40 independent suite logs for replay. `costs` normalizes CPU models by observed command times. The recorded overhead is 23.9 s for ASan, 128.9 s for TSan and 92.4 s for MSan. The holdout recorded 21.4 s, 128.1 s and 89.1 s respectively. Source before `7d7620708c8d1553f5a73e8bb85c86c091609029`, source after `5c5fa5fb38aeccd2b3701b158d262bb3d2a86e5a`. [Candidate logs and observed CPU models](raw/queue-vector-steps.tsv)

| Row | Checked-in deal | Refreshed command costs | Refreshed costs and shard 1 overhead |
| --- | ---: | ---: | ---: |
| Native plain | 518.0 s | 465.1 s | 456.7 s |
| Vector plain | 292.1 s | 295.4 s | 277.6 s |
| ASan | 634.8 s | 602.7 s | 598.1 s |
| TSan | 1121.3 s | 1067.7 s | 957.4 s |
| MSan | 821.5 s | 806.3 s | 731.7 s |

Each entry is the longest of the four simulated shards. All three columns use the held-out command times, memory peaks and shard 1 overhead. The test-only simulation excludes setup and the shared product build or wait. The 16.4-minute candidate target still requires end-to-end verification. [Full per-shard replay output](raw/held-out-plans.tsv)

## Local call-graph CPU grant

An EPYC 9V74 cloud VM with a four-CPU quota ran a vector MSan Release build at `-O3` with the pinned Clang 23.1.4. The build took 531.3 s, with 269.0 s for `main_unit_checker.c` through whole-unit optimization. Clean call-graph capture and validation ran in two, four, four, two job order. Times at two jobs were 54.868 and 51.524 s. At four jobs they were 45.476 and 42.163 s. Each run checked 46 units with identical hashes for its capture files. GitHub runners may expose a different CPU topology. [Local outputs and hashes](raw/local/)

## Reproduction

Run from the Buster PR checkout. Set `record` to this directory and place the pinned `clang` on `PATH`. The excerpts contain the job timestamps, identity, runner memory, command outcomes and successful evidence used by `costs`. The TSV records the job IDs and step names for locating the full Actions logs.

```bash
work=$(mktemp -d)
base=7d7620708c8d1553f5a73e8bb85c86c091609029
mkdir -p "$work"/{before,refreshed,adjusted,held-out}
git show "$base:tools/ci/costs.c" > "$work/costs-base.c"
clang -std=c17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing \
  -iquote tools/ci "$work/costs-base.c" -o "$work/costs-base"
clang -std=c17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing \
  tools/ci/costs.c -o "$work/costs"
for phase in train holdout; do
  mapfile -t job_ids < <(awk -F '\t' -v phase="$phase" '$1 == phase && !seen[$3]++ { print $3 }' "$record/raw/queue-vector-steps.tsv")
  logs=()
  for id in "${job_ids[@]}"; do logs+=("$record/raw/queue-log-extracts/$id.log"); done
  if [ "$phase" = train ]; then
    "$work/costs-base" collect --tests tools/ci/correctness.tests --output "$work/refreshed" "${logs[@]}"
    "$work/costs" collect --tests tools/ci/correctness.tests --output "$work/adjusted" "${logs[@]}"
  else
    "$work/costs" collect --tests tools/ci/correctness.tests --output "$work/held-out" "${logs[@]}"
  fi
done
for row in native-none vector-none vector-address vector-thread vector-memory; do
  git show "$base:tools/ci/costs/$row-O3.costs" > "$work/before/$row-O3.costs"
  for deal in before refreshed adjusted; do
    "$work/costs" plan --tests tools/ci/correctness.tests --shards 4 \
      --costs "$work/held-out/$row-O3.costs" --deal "$work/$deal/$row-O3.costs" |
      grep '^| 4 |'
  done
done
```

The local build and check used the following commands. The Ninja clean target clears only the call-graph captures between samples. On the cloud VM `LIBRARY_PATH` included a user-owned linker alias to the system `libxml2.so.2` so the pinned LLVM tools could link.

```bash
export BUSTER_HOST_ARCH=vector BUSTER_SANITIZER=memory BUSTER_SANITIZER_OPTIMIZATION=3
export BUSTER_DEBUG_INFO=0 BUSTER_LINKER=lld BUSTER_PARALLEL_CODEGEN=1
./build.sh --config Release --jobs 4
export BUSTER_COMPILER="$PWD/build/cmake/vector-memory-O3/Release/compiler"
for jobs in 2 4 4 2; do
  ninja -C build/cmake/vector-memory-O3 -f build-Release.ninja -t clean call-graph-ir
  time ./build.sh check-call-graph --config Release --jobs "$jobs"
  (cd build/cmake/vector-memory-O3/call-graph && find . -name '*.ll' -print0 | sort -z | xargs -0 sha256sum)
done
```
