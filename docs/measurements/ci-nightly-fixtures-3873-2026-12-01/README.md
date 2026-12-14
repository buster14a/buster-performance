# Nightly glue fixture time (#3873)

`bash tests/ci/nightly.sh` runs in the `CI glue fixtures` job of every pull request and merge-queue candidate. Its `nightly` fixture took 232–382 s on hosted runners, and on the slowest the job hit its 10-minute timeout. [Issue 3873](https://github.com/buster14a/buster/issues/3873) · [PR 3876](https://github.com/buster14a/buster/pull/3876)

## Where the time went

On a 4-CPU cloud machine (Intel Xeon @ 2.10 GHz), main `094ae709` ran the fixture in 402 s and the whole command in 419 s, with 389 s of user time. A timestamped xtrace of the fixture's top-level lines and a timing stand-in for `cc` attribute the time:

| Cost | Calls | Seconds |
|---|---:|---:|
| `tools/ci/nightly.sh` compiling `tools/ci/nightly.c` at `-O2` | 126 | 357 |
| the fixture's own `-O2` and ASan/UBSan builds | 2 | 7.6 |
| the two `--self-test`s | 2 | 6.4 |
| everything else (glue, Git, jq, the host identity's hashing) | | ~34 |
| total (traced) | | 405 |

`local/baseline-cc.log` lists every compile. `local/baseline-seconds-by-line.txt` gives the wall time spent at each top-level line of `tests/ci/nightly-fixtures.sh`, counting the functions it calls. The trace itself is `local/baseline-xtrace.log.xz`.

## Change and result

The first `nightly.sh` call builds the tool with the script's own command. The other 125 copy that build (`NIGHTLY_TEST_TOOL`). The ASan/UBSan build and its checks run in the background beside the glue cases. The observer's `api-failure` case logs its one-second retry pause through a stand-in `sleep` instead of waiting it. The traces of main and the PR run the same 126 `nightly.sh` calls and the same 512 assertions (273 `expect_line`, 81 `expect_match`, 73 `expect_no_match`, 15 `cmp`, 70 `test`).

Cloud machine, `bash tests/ci/nightly.sh --all`:

| | nightly | observer | whole command |
|---|---:|---:|---:|
| main `094ae709` | 402 s | 16 s | 419 s |
| PR 3876 `d320cabc` | 40 s | 14 s | 55 s |

Hosted runners (`ubuntu-26.04`, 4 CPUs). Main's runs are the 15 latest pull-request runs of `9700x.yml` that ran the full fixture on 2026-12-01 (`hosted/baseline-main.tsv`). Runs cancelled at about 413 s were superseded by a later push; the ones cancelled at 612–616 s hit the 10-minute timeout. Main's logs don't name the CPU. The PR adds the CPU model to each suite's first line, so later runs can be compared on the same model.

| | nightly | observer | glue job (successful runs) |
|---|---:|---:|---:|
| main, 15 runs | 232–382 s, median 308 s | 12–16 s | 413–549 s, mean 481 s |
| PR 3876, 2 runs on AMD EPYC 9V45 (`hosted/head-pr3876.tsv`) | 30 s, 33 s | 10 s, 10 s | 220 s, 238 s |
| PR 3876's merge-queue candidate, AMD EPYC 7763 | 40 s | 12 s | 281 s |

Main's fixture times fall into three groups, 232–278 s, 308–313 s and 343–382 s. That pattern looks like different CPU models rather than run-to-run noise: the four runs at 372–382 s also took the longest observer times (15–16 s).

## What remains

On the cloud machine the PR's fixture took 41.7 s traced (`local/head-seconds-by-line.txt`, `local/head-cc.log`):

- 5.9 s of setup: the `-O2` build of `nightly.c`, its self-test and the fake `gh` and history. The ASan/UBSan build and its checks, 9 s of one CPU, finish in the background before the suite needs them;
- 8.0 s for the evidence cases, including the first call's real build (3.3 s);
- 12.0 s for the host identity step's 15 runs and the job-sequence cases, each of which hashes the runner's real toolchain files;
- 12.9 s for the coordinator's 39 calls;
- 1.9 s for the coverage, stale and record cases.

The observer's 14 s is one `-O2` build (2.8 s) and its 22 calls of the collector.

## Reproduce

From a buster checkout:

```bash
bash tests/ci/nightly.sh --all
```

To profile, with this directory's `harness` and a new output directory:

```bash
export PROF_DIR=$(mktemp -d)
PATH="$HARNESS:$PATH" bash "$HARNESS/trace.sh" tests/ci/nightly-fixtures.sh
awk -f "$HARNESS/attribute.awk" "$PROF_DIR/xtrace.log" | sort -nr | head
awk '{ s += $1 } END { print NR " compiles, " s " s" }' "$PROF_DIR/cc.log"
```

`trace.sh tests/ci/nightly-observe.sh --glue-only` profiles the observer the same way.
