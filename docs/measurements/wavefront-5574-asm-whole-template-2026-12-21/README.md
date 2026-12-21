# buster#5574: inline-asm templates matched whole, with their operands (2026-12-21)

Head `5cb1edcfd` (branch `claude/nice-darwin-9gq90q`) against main `e5323c4`. The change touches only
`wf_lower_inline_asm_cold` and its new helpers in `c_wavefront_c17_cold.c`.

## Objects

- musl 1.2.5's 1,268 selected units (the musl gate's selection and flags), main vs head: 1,253 byte-identical;
  15 differ, all in the same place: musl's `a_store` (`mov %1, %0 ; lock ; orl $0,(%%rsp)`) contains
  `lock ; or`, so main's substring chain compiled it as `lock or %eax,(p)` (an atomic OR; a store of 0 leaves the
  value; ordinary mutex unlock uses `a_swap` and is not among them). Head emits `mov %eax,(p)` + `lock orl $0x0,(%rsp)`. Units: aio, dcngettext, sigaction, ftrylockfile,
  pthread_barrier_wait, pthread_cancel, pthread_cond_timedwait, pthread_create, pthread_mutex_timedlock,
  pthread_mutex_unlock, pthread_mutexattr_setprotocol, pthread_mutexattr_setrobust, pthread_spin_unlock,
  timer_create, timer_delete.
- `sqlite3.c` object identical base/head (checked in `run5574b.sh`).
- `build/wf_gates --arch native` on a 4-CPU AVX-512 cloud container: all nine gates pass.

## Timing (9700X, under the lock)

Binaries built in the container (clang 23.1.8, `-O3 -march=znver5`, production link line) at
`BUSTER_WF_HOT_PAD_BYTES` 0, 16 and 1040; `wf_bench --check-placements` passes for both arms.
`wf_bench --pair --reps 31 --repeat 2`, one lock hold per cell (`run5574b.sh`, `run.log`, `raw-*.txt`):

| unit | p0 | p16 | p1040 |
| --- | --- | --- | --- |
| sqlite3.c (head/base, after itself) | 1.0042 | 0.9976 | 1.0010 |
| shell.c (head/base, after itself) | 1.0101 | 0.9996 | 1.0004 |

The page-aligned hot sections keep their page offsets (1,256 functions move by exactly 4096 bytes); about 650
ordinary `.text` functions after the asm lowering move by 1,744 bytes. shell.c at p0, the one cell near 1%, does
not hold its sign at the other placements. `perf stat -r 25` on that cell, pinned to CPU 2, two rounds:

| arm | instructions:u | cycles:u | branch-misses:u |
| --- | --- | --- | --- |
| base | 36,731,202 / 36,731,225 | 15,740,516 / 15,657,695 | 210,829 / 210,752 |
| head | 36,731,184 / 36,731,207 | 15,843,941 / 15,859,233 | 211,320 / 211,505 |

Same instructions (18 apart): the cell is code placement, not work.

SHA-256 of the timed binaries:

```
430d8f77d43ab3098b53146574f982cdb2c3874409069c0b77323d044f09a250  wf-base-p0
8c03cd9220c649f589bc9c49d2470a29f0bd870b93251e494fd845f711f5c334  wf-base-p1040
9c1a88558e85c8ae0798713ccc3749cee2a561a3e6113699fbb40d28a30bd9ae  wf-base-p16
e7fb6882a0f36c285223d1e7a2c8a41f4373efe20697ac305e4355264f94f3ef  wf-head-p0
3e095e344b6cea121c5957fcdb5d6ef9295ef6c986b8119b8d52d8551b5a0baf  wf-head-p1040
2ba942e8fb95117cd19062595436ea249e035a427b410956a2e415f74ce7c0ab  wf-head-p16
```

## Exact PR head `a551463` against main `e8d332a` (`head-a551463/`)

After review: the PR's head (main `e8d332a` merged, plus the musl run set's mutex/spin smoke test in `wf_gates.c`) against
the main it merged, same builds and placements, one lock hold per cell (`run5574c.sh`), each hold also running
`perf stat -r 15` pinned to CPU 2 for both arms. Every cell's objects are identical.

| unit | p0 | p16 | p1040 |
| --- | --- | --- | --- |
| sqlite3.c (head/base, after itself) | 0.9967 | 0.9986 | 0.9983 |
| shell.c (head/base, after itself) | 0.9976 | 0.9971 | 1.0002 |

| unit | base instructions:u | head instructions:u |
| --- | --- | --- |
| sqlite3.c (p0/p16/p1040) | 102,804,443 / 102,804,570 / 102,804,567 | 102,804,407 / 102,804,535 / 102,804,531 |
| shell.c (p0/p16/p1040) | 36,737,517 / 36,737,518 / 36,737,517 | 36,737,516 / 36,737,517 / 36,737,516 |

The first run's shell.c p0 cell (1.0101) reads 0.9976 here: placement, as its equal instruction counts said.
