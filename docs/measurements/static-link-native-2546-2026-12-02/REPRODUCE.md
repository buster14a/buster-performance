# Reproduce the measurements

The compiler is Buster `7d7620708c8d1553f5a73e8bb85c86c091609029`. Build it on benchpress on the shared lock with `./build.sh --config Release`. Use a checkout named `head` beside the files from `scripts/`, in an isolated benchpress directory. Give each command its own lock hold with the session title, owner and issue URL. The scripts use private snapshot and output directories on tmpfs, pin the compiler to CPU 2, and record load and the lock holder.

```sh
export EXCLUSIVE_OWNER=2546-replay
export EXCLUSIVE_TITLE='Fresh-process static linking (#2546)'
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/2546
lock=$HOME/buster-fast-bench/exclusive.sh
"$lock" timeout -k 5 90 bash ./replay-primary.sh head primary 1
"$lock" timeout -k 5 90 bash ./replay.sh head fixed 1
"$lock" timeout -k 5 90 bash ./replay.sh head clocks 1
"$lock" timeout -k 5 90 bash ./replay.sh head warm 1
"$lock" timeout -k 5 90 bash ./diagnose.sh head printf
"$lock" timeout -k 5 90 bash ./page-policy.sh head
```

For the arena experiment, make a second checkout named `probe` at the same commit, apply `arena-prefix-experiment.diff`, and build it the same way. Run `"$lock" timeout -k 5 90 bash ./probe-run.sh`. The script rotates the compiler from `head` and four settings of the compiler from `probe` across each round. The control in `probe` keeps both default prefixes. The other settings use 512 KiB for the binding state, the output-table arena, or both. It primes each compiler’s cache separately and compares every static ELF to `head`.

To regenerate the tables from the published raw output, run these commands from this record’s directory.

```sh
sha256sum -c SHA256SUMS
mkdir raw
tar -xzf raw.tar.gz -C raw
bash scripts/summarize.sh "$PWD/raw/results/head" "$PWD/regenerated/head"
bash scripts/summarize.sh "$PWD/raw/results/probe" "$PWD/regenerated/probe"
```

`hello.c`, `empty.c`, `procbench.c`, `lists.sh`, `medians.c` and `phasemedians.c` retain the notices and contents from the original measurement record at `c8aeb9c568ffb7398d80da593774de638485b4d8`. The experimental source change is against Buster’s original driver under the project default terms. GCC, Clang, TCC and `perf` are external tools. The raw archive contains captured text, tabular data and logs.

[Original fixed list and measurement tools](https://github.com/buster14a/buster-performance/tree/c8aeb9c568ffb7398d80da593774de638485b4d8/docs/measurements/whole-build-672-2026-11-12/scripts)
