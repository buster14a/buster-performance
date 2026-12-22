# buster#5237 on the 9700X: how far code placement alone moves `buster-wf-cc`

[buster#5237](https://github.com/buster14a/buster/issues/5237)'s acceptance gate 3: the baseline placement spread over the
seven corpora. One compiler, linked at the eight pads of the guide's sweep, against itself. **Between the fastest and the
slowest pad the same code reads 0.3% (`raddbg`) to 1.5% (Lua) apart.** The shipping layout, p0, is the fastest pad on four
corpora and within 0.25% of the fastest on the other three.

- **Compiler:** the tree of buster e0e81fcb. Its `src/` and `wf_cc.c` are those of `main` 7d63b7d. The issue names
  c4a534a18; this is the code of the day, which later gates compare against.
- **Pads:** `BUSTER_WF_HOT_PAD_BYTES` and `WF_PAD_BYTES` both at 0, 528, ..., 3696 (`build.sh`). `wf_bench --check-placements`
  passes: the seven checked functions each take eight distinct page offsets, on four positions in a 64-byte line
  (`build.log`).
- **Run:** benchpress (Ryzen 7 9700X), CPU 2, no SMT sibling online, CI's staged Clang 23.1.4. One `wf_bench --pair` run a
  corpus, in one lock grant each: all eight pads interleaved, `--copies 4`, 31 rounds, two runs in a row (`sweep.sh`, the
  command lines of `9700x.yml`'s wavefront block). Every run exited 0 (`sweep.log`).

## Result

Each cell is the mean of a pad's four copies' after-itself medians against p0's mean. "Pads' range" is the slowest pad's mean
over the fastest's. The next column does the same after dropping each pad's slowest copy. The last is the largest
difference between two copies of one binary, and its pad.

| corpus | p0, ms | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | pads' range | without each pad's slowest copy | largest copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 8.701 | +0.15% | +0.14% | +0.23% | +0.65% | +0.28% | +0.23% | +0.30% | 0.65% | 0.64% | 0.64% (p2640) |
| lua33 | 7.686 | -0.25% | +0.36% | +0.42% | +0.29% | +0.21% | +1.28% | +0.92% | 1.54% | 1.23% | 1.71% (p1056) |
| musl1336 | 25.560 | +0.62% | +0.27% | +0.85% | +0.45% | +0.39% | +0.30% | +0.67% | 0.85% | 0.73% | 1.11% (p1056) |
| ctest220 | 2.355 | -0.17% | -0.19% | +0.46% | +0.16% | +0.45% | +0.25% | +0.25% | 0.65% | 0.64% | 1.11% (p3696) |
| raddbg | 32.874 | +0.13% | +0.11% | +0.25% | +0.05% | +0.05% | +0.11% | +0.27% | 0.27% | 0.31% | 0.59% (p3696) |
| radbin | 9.325 | +0.43% | +0.29% | +0.33% | +0.40% | +0.10% | +0.59% | +0.26% | 0.59% | 0.44% | 0.90% (p3696) |
| lnk | 11.908 | +0.12% | +0.16% | +0.35% | +0.05% | -0.19% | +0.11% | -0.06% | 0.54% | 0.55% | 0.44% (p2112) |

## Reading it

- **Most of the range is placement, not the files.** Dropping each pad's slowest copy leaves the range at 0.3% to 1.2%.
- **Copies are noise of the same size at a single pad.** Two copies of one binary differ by up to 0.4% to 1.7%. One Lua copy
  at p1056 read 1.6% above its three sisters. So one file at one pad mixes both effects.
- **No pad is slow everywhere.** p3168 is Lua's slowest pad (+1.28%) and reads +0.11% to +0.59% on the others; p2112 is
  `sqlite3.c`'s slowest (+0.65%) and +0.05% on `raddbg` and `lnk`.
- **For a gate:** a change that moves hot or warm functions can gain or lose about this much on a corpus with no change in the
  work done. A smaller difference needs the whole sweep, with the same offsets in both arms
  (`--check-placements BASE... ::: HEAD...`), or cycles and instructions by stage.

**Limits.** This is one sweep, with one set of file copies a pad and pads in one fixed order, so a single cell is good to
about its copies' spread over two, not to its last digit. The band belongs to this commit: another layout gives other values.

## Files

- `out/CORPUS.txt`, `.raw`, `.err`: `wf_bench`'s summary, every sample in run order, and the lock's messages.
- `sum.py`: prints the table from `out/`.
- `build.sh`, `sweep.sh`, `lock.sh`, `all.sh`: as run. `build.log`, `sweep.log`: their output, with the symbols' addresses.
- `binaries.sha256`, `COMMIT`: the measured binaries (not kept) and the tree.

---
Agent session: [private session](https://claude.ai/code/session_01TiDLnwZchLxFEXSqrno2uJ)
Model: Anthropic / claude-opus-5-6
