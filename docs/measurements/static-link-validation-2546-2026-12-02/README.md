# Native A/B of fresh-process static linker work (#2546)

Release compilers at base `598d18efc721f078318b283f5b825110b502cf0e` and candidate `a7ebe167766116545de93d6f93ed766aecfad272` ran on the Ryzen 7 9700X. The measured candidate is the base with the exact source patch in `scripts/pr-candidate.diff.gz`. The final commit also updates the binding and link guides. [Base revision](https://github.com/buster14a/buster/commit/598d18efc721f078318b283f5b825110b502cf0e) · [Issue #2546](https://github.com/buster14a/buster/issues/2546)

| Fixture and output | Fresh link stages, base → candidate | Whole build wall time, base → candidate |
| --- | ---: | ---: |
| Archived `puts`, static | 0.525 → 0.483 ms | 1.789 → 1.755 ms |
| `printf`, static | 0.526 → 0.484 ms | 1.795 → 1.750 ms |
| Archived `puts`, static PIE | 0.543 → 0.502 ms | 1.768 → 1.753 ms |
| `printf`, static PIE | 0.541 → 0.498 ms | 1.776 → 1.751 ms |
| Archived `puts`, dynamic PIE | 0.060 → 0.058 ms | 1.236 → 1.213 ms |
| `printf`, dynamic PIE | 0.060 → 0.058 ms | 1.240 → 1.216 ms |

The archived fixture's static link fell by 8.0%. The binding and checking stage accounts for 36 µs of the 42 µs change. The matched baseline belongs to this campaign. The earlier native replay measured 0.458 ms on an older revision and used a different mix of commands. The issue's 0.294 ms acceptance target remains unmet. [Earlier native replay](https://github.com/buster14a/buster-performance/tree/5cc4bea87978bf1563a4a4c0b148b415a9bcffd4/docs/measurements/static-link-native-2546-2026-12-02)

## Method and verification

- Runs were pinned to CPU 2 under the shared lock. Both compilers used the same `./build.sh --config Release` toolchain. The capture records the kernel, libc, page policy, lock holder and host load.
- `procbench` rotated 24 rows over 48 rounds. Every timed invocation starts a fresh compiler process. The two compilers use separate, primed snapshot caches and overwrite existing outputs on tmpfs. The wall-time rows include a separate warm-up in each round. The instrumented rows sum `runtime`, `executable` and `write` per process before calculating the median.
- All six fixture and link-kind pairs produced byte-identical executables. The smoke commands assert each executable's stdout, and the timed writes are compared again. `output-hashes.txt` records the generated artifacts' identities.
- The Release `test-link`, `test-bind --cross-check`, `test-snapshot`, `test-executable`, `test-static --cross-check` and `test-dynamic --cross-check` passed in the repository's parallel runner. `raw.tar.gz` retains the full log.
- The native flat profile comes from the earlier `7d7620708` Release build of the archived static fixture. The retained text reports count cycles and page faults across fresh processes. The matched A/B section above is the performance result for the submitted patch.

## Reproduction

Place the files in `scripts/` in an isolated benchpress directory beside two checkouts named `pr-base` and `pr-head`. Check out the base revision in both and apply the patch in `pr-head` with `gzip -dc pr-candidate.diff.gz | git -C pr-head apply -`. Build each under a separate shared-lock hold with `./build.sh --config Release`. Compile `procbench.c` with `cc -O2 procbench.c -o procbench`. Under the shared lock, run `timeout -k 5 120 bash ./pr-compare.sh`. Run `./build/compiler parallel --jobs 8 /path/to/pr-check.tests` from the candidate tree under its own hold.

The summaries can be rebuilt from the stored captures.

```sh
sha256sum -c SHA256SUMS
mkdir raw
tar -xzf raw.tar.gz -C raw
cc -O2 scripts/medians.c -o medians
./medians raw/results/pr-comparison/runs.tsv > regenerated-wall.tsv
bash scripts/stage-medians.sh raw/results/pr-comparison > regenerated-stages.tsv
cmp regenerated-wall.tsv wall-summary.tsv
cmp regenerated-stages.tsv stage-summary.tsv
```

The archived `hello.c`, `procbench.c` and `medians.c` retain their original notices and content. The candidate patch adapts Buster's linker under the project default terms. [Original campaign sources](https://github.com/buster14a/buster-performance/tree/c8aeb9c568ffb7398d80da593774de638485b4d8/docs/measurements/whole-build-672-2026-11-12)
