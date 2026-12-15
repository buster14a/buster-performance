# The start order from the 9700X's own build (#5164)

[buster14a/buster#5164](https://github.com/buster14a/buster/issues/5164) finishes #5156's follow-ups. #5156 rewrote
`cmake/BusterStartOrder.txt`, the functions the toolkit's commands run at their start, from traces in a cloud container
(Clang 23.1.8 and that container's static glibc). This record traces the same commands on the 9700X (`benchpress`)
and compares the two lists. Every build, trace and timed batch ran under `~/buster-fast-bench/exclusive.sh`, one hold
each.

- **Revision:** `90d6c7416e6b110a28acc519365827b02eee9eef`, main at `789cf087` plus #5164's license commit. The
  later arena-admission commit changes only error paths.
- **Toolchain:** the 9700X job's own, Clang 23.1.4 (LLVM `7a941dfb`), with lld and the start order on
  (`out/build-*.log`: `static: TRUE, start order: TRUE`, no symbol-ordering warnings).
- **Old:** the tree's list as #5156 wrote it. **New:** the list written here (`scripts/BusterStartOrder.new.txt`).

## How the new list was made

`scripts/setup.sh`:

- built the old tree;
- traced it with `start-trace` (`BUSTER_EXIT_HELPER=0`) on two commands: `assemble` of a three-line `.s` file, and
  `link-foreign` of a clang-built hello program's object with clang's own lld line (`out/link-args.txt`);
- wrote the body with `start-order out/symbols.txt out/assemble.txt out/link.txt` (`out/body.txt`).

The result is 487 addresses: 195 local functions (796 KB) and 150 by name (123 KB). The old list had 457 addresses:
197 local functions (748 KB) and 134 by name (111 KB).

The lists differ mainly in the C library's functions. The container's static glibc selected variants such as
`__memchr_evex_rtm` and `__strlen_evex`, which the 9700X build doesn't have; Zen 5's IFUNC choices there are
`__memchr_evex512`, `__strlen_evex512` and the like. lld could not place the old names (31 names are only in the new
list, 17 only in the old).

## A/B

`scripts/ab.sh` built the new tree and copied both executables with `cp`, so that their page caches were written
alike, as buster-performance `c-path-deletion-5156-2026-12-15` found was needed. It then alternated the copies.

**Small commands** (`out/stat.tsv`): 20 rounds each of a small link (the hello object) and a small `assemble`, under
`perf stat`, pinned to CPU 2.

| Command | Old: faults, task-clock median | New: faults, task-clock median |
| --- | --- | --- |
| link-foreign | 139, 0.445 ms (mean 0.462) | 139, 0.450 ms (mean 0.456) |
| assemble | 83, 0.350 ms (mean 0.357) | 81, 0.350 ms (mean 0.353) |

**Benchmarks:** three rounds each, pinned to CPU 2 (`benchmark-link --cpus 2 --no-linker-fork`). The medians'
new/old ratios (`summary.tsv`, from `scripts/summarize.py` with old as base, new as head):

| Benchmark | Lines | Geometric mean | Range |
| --- | --- | --- | --- |
| `benchmark-assembler` (total) | 1 | 0.990 | |
| `benchmark-link` (link-foreign's lines) | 48 | 0.998 | 0.941 to 1.051 |

The new list is not slower, so #5164 keeps it.

## Notes

- `out/build-old.log` lists one busy process as the old build's lock was taken: a `git` 0 seconds old, this record's
  own clone. No timed batch listed any.
- `out/inside-*.txt` holds the busiest processes and the load inside each benchmark's hold.
- `out/symbols.txt.xz` is the old build's `readelf -sW`, compressed.
