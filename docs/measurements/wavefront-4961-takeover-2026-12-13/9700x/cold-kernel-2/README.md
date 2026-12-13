# Cold `sqlite3.c` kernel cycles, second pass (buster#4961)

This record covers the M2 table's cold kernel-cycle row, `wf_bench --perf-reps 5` on `sqlite3.c` (gate 4.5 M). At
`3fa61c2ad` it was the one unmet row of the table. All runs are on the 9700X, under the host lock. The scripts are in
`scripts/` and the measurement-only patches in `patches/`; none of the patches is for commit.

## Starting point

The row at `3fa61c2ad` (`arms/mrow-noise.txt`, three rounds):

| run | kernel cycles |
|---|---|
| unpinned | 4.64, 4.57, 4.61 M |
| pinned to one CPU | 4.58, 4.57, 4.57 M |

Pinning is not the offset against `perf stat -r 15` with four events (`karms.sh`, 4.24 to 4.47 M). The row's six events
and five repetitions read 0.1 to 0.3 M higher, and the same binary reads up to 0.15 M apart in different sessions.

## Where the kernel time goes

`profile/kprof2-dfdf/` holds 40 cold compiles. The table restricts the samples to the compiler's own process
(`--comm cc`, 83.6% of all samples); shares are of all samples.

| part | share | notes |
|---|---|---|
| `madvise` populates | 19.3% | 511 pages in 21 calls, about 2.1 K cycles a page (GUP: two PTE locks, allocation, zeroing, LRU) |
| page faults | 24.3% | huge-page faults 6.2%; file faults 4.0% (source fault-around and text); the rest 4 KB anonymous |
| object write | 15.1% | 2,175,216 bytes into existing tmpfs pages: page-cache lookup, folio lock and unlock, and the copy |
| `openat` | 6.3% | 203 opens, 28 failing (`profile/strace-sqlite-paths.txt`) |
| `read` | 3.7% | 169 header reads |
| `execve` | 3.4% | |
| timer and softirqs | 3.6% | includes RCU frees of earlier processes' page tables |
| `close`, `fstat`, `getdents64` | 1.2%, 1.0%, 0.6% | `fstat` gives the dev/ino identity behind `#pragma once` and replay, so it stays |

Process exit does not appear in the profile.

### Which pages

`pages/mincore-*.txt` are maps of resident pages at exit from a copy that calls `mincore` (`patches/t-mc.patch`):

- **The 4 KB slab:** about 1,010 resident pages over 31 two-megabyte regions. No region holds more than 107.
- **Faulted, not populated:** 226 of those pages (`pages/mincore-runs.txt`), led by `lazy_tok_d` 36, `lazy_tile` 18,
  `lazy_protos` 14, `pp_tok_data` 12 and `data_sec` 11.
- **The four huge pages:** forced to 4 KB pages (`WF_NOTHP=0x17`, `pages/mincore-nothp.txt`), the hot tables touch 464
  of 512 pages, the work slab 171, header text 206 and the object 512.
- **Pages faulted twice:** only 7.

## What did not work (runtime arms on one binary, `karms.sh`)

| arm | kernel cycles | task-clock | file |
|---|---|---|---|
| head | 4.29-4.48 M | 10.18-10.33 ms | each file |
| eight slab regions given huge pages (61-107 touched pages each) | 6.69-6.75 M | +0.5 ms | `arms/karms-thp1.txt` |
| two of them (189 populated pages) | 4.71-4.74 M | +0.05-0.08 ms | `arms/karms-thp1.txt` |
| populates only for tables read before written | 4.48-4.50 M, user +0.37 M | +0.05-0.12 ms | `arms/karms-pop1.txt` |
| no populates | 4.56-4.62 M, user +0.5 M | +0.08-0.17 ms | `arms/karms-pop1.txt` |
| hot tables in 4 KB pages | 5.22-5.25 M | +0.21-0.28 ms | `arms/karms-nothp1.txt` |
| object buffer in 4 KB pages | 4.96-4.98 M | +0.12-0.18 ms | `arms/karms-nothp1.txt` |
| work slab in 4 KB pages | 4.29-4.40 M | same | `arms/karms-nothp1.txt` |
| header text in populated 4 KB pages | 4.32-4.33 M, user -0.05 to -0.23 M | -0.01 to -0.07 ms | `arms/karms-nothp1.txt` |

The populates pay against faults. Solving the arms gives about 0.3 to 0.38 M for each extra huge page, against
about 1.4 to 2.2 K for each populated 4 KB page, so a new huge-page region pays only above roughly 170 to 220
touched pages. The profile charged a huge-page fault 86 K, because it does not see the zeroing's cache and compaction
cost.

### Refuted candidates, qualified in full

Both were built by `build-cc2.sh` at three code placements, against head built the same way.

- **`k21-compact-tile/`** lowered `BUSTER_WF_TILE_MAX` from 262,144 to 98,304, so that the tile, its second buffers
  and the identifier hash table fit the work slab's huge page. The row fell to 4.23-4.29 M at every placement, with
  objects identical on 1,592 units. But `wf_gates`' tile gate failed: RAD's `raddbg_main.c` has a top-level item
  larger than 147,456 tokens (`radmax.txt`; 196,608 compiles). The tile maximum bounds a whole top-level item, a
  deferred macro invocation and a deferred inline body.
- **`k22-work-two-huge-pages/`** gave a large unit's work slab a second huge page for the same buffers, and moved
  header text to populated 4 KB pages, keeping four huge pages. The row read 4.62-4.76 M against head's 4.40-4.58 M:
  the second huge page cost more than the 146 pages it saved. `wf_gates` passed 9/9.
- **`k23-header-page-three-buffers/`** put the hash table and all three second buffers in the header text's huge
  page, leaving 1.04 MiB for header text. Results:
  - the row fell to 4.24-4.43 M against 4.39-4.56 M;
  - cold `sqlite3.c` per-round ratios were 0.9944, 0.9875 and 0.9931, and `raddbg-assets.c` 0.97;
  - `wf_gates` passed 9/9, and objects were identical;
  - but `shell.c` was 1.7-2.1% slower at every placement. Its 1.43 MB of header text
    (`header-pages.txt`) passed the huge page into 4 KB faults.

## The kept change (`k24/`)

Header text has a 2 MB huge page in a large single unit: one whose source is 64 KB or more. It is 824 KB of
`sqlite3.c`'s headers and 1.43 MB of `shell.c`'s. The kept change places two things there:

- the identifier hash table (256 KB, which every large unit populated whole), below the header text;
- the tile's second data buffer at the top, with a 49,152-token tile's part of it inside the huge page and its
  unused end past it. Header text skips its range, which leaves 1.54 MB for header text.

The second kind and length buffers stay in the slab, populated. The slab layout and the tile maximum are unchanged.
Batches and small units take the old path.

It landed as buster `f8bbbd890` and was qualified by `scripts/qual-k24.sh` against head `3fa61c2ad`. Both were
built by `build-cc2.sh` at placements 0, 1040 and 2096. Results are in `k24/`.

**The gated row.** `wf_bench --perf-reps 5`, three rounds interleaved over both binaries at three placements:

| run | k24 | head | k24 minus head, each pair |
|---|---|---|---|
| `row.txt` | 4.35-4.92 M | 4.50-5.18 M | -0.11 to -0.49 M |
| `row2.txt`, the re-read | 4.42-6.60 M | 4.53-7.16 M | -0.11 to -1.37 M in 8 of 9 pairs (+0.31 M in the first) |

Both runs were disturbed. When each run took the host lock, the lock's log showed a process outside it: a `cc1` on
CPU 0 for `row.txt` and a `git` at 148% CPU for `row2.txt`. The runs are pinned to CPU 2, with SMT off. In the
disturbed rounds head read 5.12-5.18 M (`row.txt`, round 1) and up to 7.16 M (`row2.txt`, rounds 1 and 2).
`row.txt`'s third round read at earlier sessions' levels: there k24 read 4.35-4.39 M against head's 4.50-4.58 M. The
M2 table's own run of k24 (`k24/m2.txt`) read 4.23 M.

**Cold compiles.** Paired over 31 rounds, per-round ratios to head at the three placements:

| unit | p0 | p1040 | p2096 |
|---|---|---|---|
| `sqlite3.c` | 0.9912 | 0.9910 | 0.9899 |
| `shell.c` | 0.9871 | 0.9883 | 0.9861 |
| `raddbg-assets.c` | 0.9908 | 0.9890 | 0.9883 |

**Batches.** One process each, 21 rounds:

| batch | ratio to head |
|---|---|
| musl | 1.0017 |
| musl shuffled | 1.0008 |
| Lua | 1.0050 |
| c-testsuite | 0.9879 |

These are within the noise of runs that change no batch code: k21 to k23 read 0.9935 to 1.0064.

**Objects and gates.**

- Objects are identical on 1,592 units (`fixcmp.txt`).
- Batch equals single in given, reverse and shuffled order for musl's 1,336 and syn's 200 units (`bvs-*.txt`).
- `wf_gates` passed 9/9, RAD included (`gates.txt`).

**The M2 table** (`k24/m2.txt`, placement 0):

| row | k24 | gate |
|---|---|---|
| `sqlite3.c` kernel cycles | 4.23 M | 4.5 M |
| musl's one-process batch | 34.74 ms | 35 ms |

The rest of the table is unchanged.
