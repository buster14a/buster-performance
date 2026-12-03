# Replacing a larger SQLite object on compressed Btrfs

Two experimental changes to Buster’s tape object writer were evaluated against `a86d7d8aaef9a7c14763f084865cd48491c21cd7`. The first eliminated the observed stalls but introduced a new failure during a second write. The second preserved the desired file length but still stalled. Both were kept as experiments. The investigation began with the file-replacement measurements for [the debug-line PR](https://github.com/buster14a/buster/pull/4041).

The intended output in every run was the same 1,449,024-byte tape-compiled SQLite object, SHA-256 `abfde1f82aaa4acd43fdde7bb7f64bc458266f2b7f484713d31ace7fb95f434b`. Before timing, the collector wrote the exact seed for that case to the existing pathname and checked its digest. After timing it compared the output digest and verified the tape producer. All 400 regular invocations produced the expected object.

| Seed on Btrfs | Seed bytes | Base runs above 20 ms | Identical base copy | Rewrite last page | Trim before final write |
| --- | ---: | ---: | ---: | ---: | ---: |
| Just-written SQLite debug object | 2,211,264 | 2/24 | 4/24 | 0/24 | 5/24 |
| SQLite with an extra 16 KiB table | 1,465,448 | 3/24 | 3/24 | 0/24 | 2/24 |
| Same debug object, flushed with `sync -d` | 2,211,264 | 0/24 | 0/24 | 0/24 | 0/24 |
| Identical plain object | 1,449,024 | 0/24 | 0/24 | 0/24 | 0/24 |

The 20 ms column counts slow observations against a typical compile of about 14 ms. `summary.tsv` also reports the unfiltered median, nearest-rank 90th percentile, maximum, and CPU-time median. On the just-written debug object the four elapsed medians were 14.056, 14.037, 13.858 and 14.085 ms in table order. The smaller size in the debug-line PR can expose an existing filesystem cost when one build replaces a larger object produced by another.

## Write-error behavior

The base writes the complete new image using `writev` and then truncates to the exact size. The first prototype also wrote the complete image. It truncated to the preceding page boundary and rewrote the final 3,136 bytes from the retained section vectors. The second wrote the ELF header, trimmed first to the page just above the result and then to the final length, and wrote the rest of the image.

With the previous debug object in place, `strace -f -yy -s 1 -e trace=writev,ftruncate,lseek -e inject=writev:error=ENOSPC:when=2` simulated a full disk on a second vector write. The base finished successfully with the correct digest using one vector write. The first prototype returned an error and left the output and its hard link at 1,445,888 bytes. The second returned an error at the expected final length but with an incorrect digest. [System calls, exit status, file lengths and hashes](write-error.txt)

## Replay

Use the revisions and toolchain in the [SQLite debug comparison](../tape-dwarf-line-advances-2026-12-03/README.md). For each candidate, unpack the corresponding patch and apply it to a clean copy of the stated base. Build all compilers from the same directory using `BUSTER_HOST_ARCH=znver5 ./build.sh --config Release --jobs 8`. Copy the base executable for the fourth binary. `artifacts.sha256` records the measured executables and input hashes.

The compiler invocation used the frozen SQLite `--tape -c` flags and source from the debug comparison, omitting `-g` for the timed compile. The larger debug seed used the same source with `-g`. The extra-table seed is the regular tape compile of the following translation unit with the frozen SQLite directory on the include path.

```c
#include "sqlite3.c"
const unsigned char extra_table[16384] = {1};
```

Build `probe.c` to prepare each seed with `./probe 0 seed.o out.o`. This writes the seed bytes in place. In the flushed case run `sync -d out.o` afterward. Use one common output pathname for all four binaries in a given case. Compare SHA-256 before and after the timed invocation.

Benchpress used the project’s exclusive lock separately for every timed sample, Linux 6.18.50-2-lts on the Ryzen 7 9700X, CPU 2, its performance governor, perf 7.2.9-1 and Clang 23.1.4. One warmup per binary preceded 24 measured rounds. The four orderings BHRC, HCBR, CRHB and RBCH were followed by CHRB, HBCR, BRHC and RCBH. This block ran three times. B is the base, H the early-trim candidate, R the tail-rewrite candidate and C the identical base copy.

The timer measures `CLOCK_MONOTONIC_RAW` between `fork` and `wait4` and records child resource usage. The PMU counters include the common launcher. `samples.tsv` includes the four seed conditions, per-run checks, elapsed time, user and system times, page faults and context switches. `perf.txt.gz` retains the actual compiler command and perf output. `host-load.txt.gz` retains the lock’s busy-process notices and the before/after load and process snapshots for every observation.

---
Agent session: 6b10a339-cc48-83eb-b530-cc5ac6960050 (Codex thread ID, no share URL is exposed)
Model: OpenAI / GPT-6
