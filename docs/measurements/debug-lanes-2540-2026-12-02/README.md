# SQLite debug compilation on the Ryzen 7 9700X

Parallel debug publication cut the eight-lane `sqlite3.c` debug stage from **9.35 ms to 5.37 ms** and the `-g` shell build from **158.10 ms to 153.54 ms**. The debug shell build was faster in all 11 measured rounds. The median paired saving was 4.54 ms, with a range of 3.18 to 11.05 ms. [Issue #2540](https://github.com/buster14a/buster/issues/2540) · [PR #3840](https://github.com/buster14a/buster/pull/3840)

## SQLite shell build

Wall time in milliseconds, medians of 11. Overhead is the difference of the plain and `-g` medians.

| Placement | Revision | Plain | `-g` | `-g` overhead |
| --- | --- | ---: | ---: | ---: |
| One lane | Before merge | 181.02 | 206.06 | 25.04 (13.8%) |
| One lane | Merge | 180.12 | 206.14 | 26.02 (14.4%) |
| One lane | `main` snapshot | 183.19 | 209.54 | 26.35 (14.4%) |
| Default, eight lanes | Before merge | 142.53 | 158.10 | 15.57 (10.9%) |
| Default, eight lanes | Merge | 141.48 | 153.54 | 12.06 (8.5%) |
| Default, eight lanes | `main` snapshot | 144.36 | 156.02 | 11.66 (8.1%) |

Across the merge, the one-lane shell's `-g` wall median increased by 0.09 ms. With eight lanes, the wall median fell by 4.57 ms while median user cycles across workers increased from 1,148 M to 1,165 M. The `main` snapshot includes subsequent compiler changes, including #3880. [Sample ranges and counters](summary.tsv) · [#3880](https://github.com/buster14a/buster/issues/3880)

## `sqlite3.c` debug stage

Median driver clock in milliseconds for `-c -g sqlite3.c`.

| Placement | Before merge | Merge | `main` snapshot |
| --- | ---: | ---: | ---: |
| One lane | 12.636 | 12.555 | 12.690 |
| Default, eight lanes | 9.348 | 5.365 | 5.618 |

The plain single-source `-c` command takes the direct-to-ELF path on these inputs and reports one lane even under the default placement. Its wall-time difference from `-c -g` also includes switching to the full pipeline. The shell's two-input command uses the full pipeline in both modes. [Driver at the measured `main` snapshot](https://github.com/buster14a/buster/blob/7d7620708c8d1553f5a73e8bb85c86c091609029/src/buster/compiler/c_checker_driver.c#L18569)

## Method

- The first parent of the merge is `60c258c9` and the merge itself is `124f62c3`. Their comparison isolates PR #3840. The snapshot `7d762070` was `main` when the run started on December 2, 2026. [Parent](https://github.com/buster14a/buster/commit/60c258c9107e5561a6c29a16fca3284773b25acb) · [Merge](https://github.com/buster14a/buster/commit/124f62c3ef374d3cef7fd64407ee90e225bf3e7c) · [Snapshot](https://github.com/buster14a/buster/commit/7d7620708c8d1553f5a73e8bb85c86c091609029)
- The three compilers were built on Benchpress with `BUSTER_HOST_ARCH=znver5 ./build.sh --config Release --target compiler` and the repository's staged Clang 23.1.4. The inputs are the frozen SQLite 3.53.2 amalgamation and the workload flags from the November 12 record. The raw directory includes the commands, input and compiler hashes, and host load around each measurement. [November 12 record](../whole-build-672-2026-11-12) · [Raw data](raw)
- The one-lane run uses `--lanes 1` on CPU 2, with its SMT sibling offline and the performance governor. The default run omits `--lanes` and pins to CPUs 0–7, one logical CPU per physical core. Each placement uses a separate Benchpress lock hold for one `procbench` invocation. The runner rotates case order for twelve rounds. The first round warms the caches and is excluded from summaries. Outputs go to tmpfs, with a separate runtime cache per compiler. All compiles request `--time-stages`. [Commands and placements](raw/lists)
- `procbench` records wall time from process release to `wait4`, and the Buster driver reports the `debug` stage for the single-source command. [Pinned `procbench.c`](https://github.com/buster14a/buster-performance/blob/8c55bbbe55dcf351ab77bb2b98e1f49265ac4412/docs/measurements/whole-build-672-2026-11-12/scripts/tools/procbench.c) · [Individual samples](raw/runs.tsv)

To replay on Benchpress, put the pinned `procbench.c` next to the scripts in a fresh task directory. Run `./build.sh`, capture the output directory with `outputs=$(./measure.sh)`, and use the repository lock for `timeout -k 5 30 ./verify.sh "$outputs"`. [Build](build.sh) · [Measure](measure.sh) · [Verify](verify.sh)

## Correctness

The `sqlite3.c` object and the linked shell are byte-identical across the merge, both with and without `-g` at one and eight lanes. All 12 shell variants from the three compilers ran `select 6*7, sqlite_version(), sqrt(2.0);` and returned `42|3.53.2|1.4142135623730952`. The PR's hosted CI also passed the full debug cross-checks. [Hashes and execution outputs](raw/verify.log) · [Hosted CI](https://github.com/buster14a/buster/actions/runs/46521399924)
