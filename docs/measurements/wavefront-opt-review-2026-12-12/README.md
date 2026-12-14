# buster#4964 (Wavefront-Opt): what clang already does, and ceilings on the 9700X

Measurements behind a review of [buster#4964](https://github.com/buster14a/buster/issues/4964) as it stood on
2026-12-12 at 13:32 UTC (`issue-4964-as-reviewed.md`, SHA-256 `8a2e5ffb6dc0a945…`). The review is
[`review.md`](review.md). The issue claims 10 to 100 times `clang -O3 -march=znver5` on named loop shapes; this record
checks what clang emits for those shapes and how fast a hand-written AVX-512 form of each runs.

Taken 2026-12-12 on the Ryzen 7 9700X (`benchpress`), pinned to CPU 2, each run under `exclusive.sh` (no other busy
process was listed), Linux 6.18.50-2-lts, governor `performance`, boost on.

- **Compiler:** the staged Clang 23.1.4 (`7a941dfb`), `-O3 -march=znver5`, for the plain loops and the hand-written
  ones alike. Clang 23.1.8 in the session's container emits the same instructions for `premises/`.
- **Counters:** user cycles and branch misses by `perf_event_open`, two events; each was running 100.00% of the time it
  was enabled (the last line of every run).
- **Runs:** nine of `ceilings/build/ceilings` (2.98 s each). A cell is the median; where the runs differ by more than 2%
  the range follows in parentheses (`ceilings/summary.txt`, from `ceilings/runs/`).
- **Checked before timed:** `main.c` compares each hand-written form's bytes with the plain loop's on the timed input.

## 1. What clang emits for the loops the issue says it leaves alone

`premises/premises.c` and `premises2.c`, compiled to assembly; `summarize.py` lists each function's widest register and
notable instructions (`premises.summary.txt`, `premises2.summary.txt`).

| loop | the issue | clang 23.1.4 emits |
| --- | --- | --- |
| bit reversal of each byte, three swaps | Engine A rule 2's first example, "40×–64× over `clang -O3`" | vectorized on zmm with `vgf2p8affineqb` |
| bit reversal of 32 bits | the same rule | `bswap` and `vgf2p8affineqb` |
| a three-input boolean function over arrays | §1: clang "misses `vpternlogd`" | `vpternlogd` on zmm |
| `while (x) { x &= x - 1; c++; }` | Engine A rule 5 | `popcnt` |
| a polynomial sum; division and remainder by constants | Engine A rule 5 | a closed form with no loop; `mulx` |
| `while (s[n]) n++` | Engine B family 1, sentinel loops | a call to `strlen` |
| early exit over an array whose extent is known | §1: the vectorizer "refuses" early exits | vectorized: `vpcmpeqb` on zmm and `kortestq` |
| conditional sum, integer dot product, five-point stencil, i-k-j matrix product | | vectorized on zmm |
| compaction, early exit through a pointer of unknown extent, prefix sum, table CRC, bitwise CRC, histogram, insertion sort | left scalar | left scalar |
| i-j-k matrix product | "~2–5 GFLOP/s" | one scalar fused multiply-add chain |
| a 16-entry table over a stream | left scalar | "vectorized" by extracting and inserting each byte |

Without the `restrict` qualifiers clang still emits `vgf2p8affineqb` and `vpternlogd`, behind overlap checks.

`premises/victim.c` is §3.2's "branchless 16-lane victim eviction in 3 instructions": the three intrinsics compile to 14
instructions, nine of them `_mm512_mask_reduce_max_epu32`.

## 2. Ceilings: clang's code for the plain loop against a hand-written AVX-512 form

`ceilings/naive.c` holds the plain loops and `best.c` the forms the issue describes, written by hand. They are one
session's kernels and not proven optimal, so a figure here says "at least this much is there".

| loop | the issue claims | measured, plain loop's cycles over the hand-written form's |
| --- | --- | --- |
| bit reversal of bytes | 40×–64× | **1.0×** (0.016 cycles a byte either way) |
| compaction of 65,536 `uint32`, `if (in[i] < t) out[k++] = in[i]` | 20×–80× | **71×** (56 to 72) at 50% kept; 18.7× (12.6 to 19.5) at 10%; 17.3× (14.6 to 17.9) at 90%; 5.7× (3.5 to 6.5) at 1%; 5.6× (5.4 to 6.2) at 99% |
| the same against `out[k] = in[i]; k += in[i] < t;` in the source | | 4.8× (3.3 to 4.8); clang's code for it runs at 0.91 cycles an element at every rate |
| early exit through a pointer of unknown extent | 15×–60× | 1.8× with the hit at byte 7, 3.5× at 15, 6.2× at 31, 8.6× at 63, 14.7× at 127, 34× at 255, 50× to 52× at 1,023, 54× to 61× at 4,095 |
| the same by glibc's `memchr` | | 0.8× at 7, 5.3× at 63, 25× at 255, 78× at 4,095 |
| prefix sum of `uint32` | 8×–16× | **3.1×** (1.00 cycle an element to 0.32; two other forms 2.8× and 2.3× at best, `prefix2.txt`) |
| prefix sum of `uint8` | 8×–16× | 9.1× |
| histogram of bytes, four private tables | 3×–6× | **0.9×** on uniform bytes, 1.0× on runs of equal bytes, 1.8× when all are equal |
| a 16-entry table, by `vpshufb` | 15×–30× | **52×** |
| table CRC-32 | 15×–40× | the plain loop runs at 8.0 cycles a byte; the folded form was not built |
| matrix product of `float`, i-j-k, n = 96, 192, 480, 960 | 30×–100×, ≥ 75% of the peak, bit-exact | **50×, 74×, 105×, 117×**; 87% to 97% of 64 flops a cycle (322 GFLOP/s at n = 960); the same bits as clang's i-j-k code |
| the same against the source written i-k-j | | 4.3×, 3.4×, 4.0×, 4.8× (clang's i-k-j code gives the same bits too) |
| sort of 16 `uint32`, a bitonic network against insertion sort | 10×–35× | 21× on random input, 4.9× reversed, 3.5× with one pair swapped, **0.7×** on sorted input |

What bounds each:

- **Compaction.** The plain loop mispredicts 0.50, 0.11 and 0.011 times an element at 50%, 10% and 1% kept; its cost is
  those. The hand-written form runs at 0.17 to 0.28 cycles an element at every rate; its spread between runs follows
  where the two buffers land.
- **Early exit.** The plain loop takes about one cycle a byte, so the ratio is the distance to the hit. Aligned 64-byte
  blocks cost 6 cycles for a hit in the first block.
- **Prefix sums.** The plain loop is one add an element on a one-cycle chain. Sixteen 32-bit lanes need four
  shift-and-add steps; 5.1 cycles a block of 16.
- **Histograms.** A histogram stores once an element, and clang's loop already runs at 0.80 to 1.18 cycles a byte on
  this core, repeated keys included. At two stores a cycle no form of it goes under 0.5.
- **Matrix product.** Twelve fused multiply-add chains (6 rows by 32 columns) keep each `c[i][j]`'s additions in the
  plain loop's order and both units busy. It needs `n` a multiple of 96 and no overlap, which the kernel assumes and a
  compiler has to test. Under that load the clock reads 5.2 to 5.5 GHz.
- **Sorting.** The network costs 21 cycles whatever the input; insertion sort costs 16 on sorted input and 448 on random.

## 3. Two forms the issue describes that fault where the plain loop does not

`ceilings/guard.c`, on the 9700X (`ceilings/guard.txt`):

```text
find(p, 4096, 'z'), where p points at the last 16 bytes of a page and p[3] is 'z':
  plain loop (clang -O3)                         returns 3
  aligned 64-byte blocks (best.c)                returns 3
  aligned, four blocks a branch (best.c)         returns 3
  the issue's bounded form: blocks up to the bound killed by signal 11 (Segmentation fault)
compact(out, in, 16, 100), which keeps 3 of 16, where out is 3 elements that end a page:
  plain loop (clang -O3)                         returns 3
  vpcompressd and a masked store (best.c)        returns 3
  vpcompressd and a whole-vector store (best.c)  killed by signal 11 (Segmentation fault)
```

- Engine B family 1 reads "4×64B unrolled scans" up to the loop's bound. A bound is not a promise that the bytes
  exist: the plain loop stops at the first hit. The aligned forms read only blocks that hold a byte the plain loop
  reads, and are as fast (section 2).
- Engine B family 2 allows a "vector/masked store". The whole-vector store writes up to 15 elements the plain loop never
  writes. The masked store costs nothing measurable.

## 4. The engine's address-taken scan misses `&((x))`

The issue's premise 3 takes the set of address-taken locals from the engine as solved. `wavefront-address-of/` builds
`buster-wf-cc` at `4c2484d6b` as `docs/commands/wavefront.md` says and compiles seven probes (`run.txt`):

```text
b1: clang -O0 exits 2; wavefront exits 2      int* p = &(x);
a1: clang -O0 exits 2; wavefront exits 139    int* p = &((x));
a2: clang -O0 exits 2; wavefront exits 139    set(&(LVALUE(x))); with #define LVALUE(v) (v)
a3: clang -O0 exits 2; wavefront exits 2      set(&*&x);
a4: clang -O0 exits 2; wavefront exits 2      set(n ? &x : &y);
a5: clang -O0 exits 2; wavefront exits 2      set(& /* comment */ x);
a6: clang -O0 exits 2; wavefront exits 2      two reads of a volatile int
```

In `a1` the engine keeps `x` in `ebx`, copies its value into the pointer and stores through address 1 (the
disassembly ends `run.txt`). `wf_scan_addr_taken_cold` (`c_wavefront_lower.c:9038`) names the local from the one or
two tokens after `&`. The two failing probes dump core: rerun with `ulimit -c 0`.

## Not measured

The folded CRC, outer-loop SPMD, AoS to SoA, the e-graph, Engine E and every compile-time figure of the issue: none
has a kernel here. `review.md` checks those against the repository's records and the issue's own arithmetic.

## Files

- `issue-4964-as-reviewed.md`: the issue's body as reviewed.
- `review.md`: the review, with its corrections.
- `astra/`: GPT 6.3 Astra's review and `checks.py`, as the owner relayed them.
- `neon-response.md`: the first version's author's response to both reviews, as relayed.
- `ceilings/`: `naive.c`, `best.c`, `main.c`, `prefix2.c`, `guard.c`; `build.sh` and `run.sh` (the recipe, in this
  record's layout); `runs/run1.txt` to `run9.txt`; `summarize_runs.py` and its `summary.txt`; `prefix2.txt`; `guard.txt`.
- `premises/`: `premises.c`, `premises2.c`, `victim.c`, `summarize.py` and the two summaries from the 9700X.
- `wavefront-address-of/`: the probes, `run.sh` and `run.txt`.

Binaries (SHA-256, first 16 digits): `ceilings` `20a63ed27392f50d`, `guard` `b710c78645693716`, `prefix2`
`972b94bc6835082b`, `buster-wf-cc` `20a1a7af2bfd6ab5`. The working tree is `~/buster-fast-bench/4964-review-claude/` on
benchpress.
