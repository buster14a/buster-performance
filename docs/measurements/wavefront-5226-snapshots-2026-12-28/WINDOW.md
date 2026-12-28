# How much independent work can wait for publication?

**Among the three tested policies with a 256-slot, 4 MiB buffer, completion hints had the greatest share of body tokens already available at the cursor on all three inputs.** Lexical discovery was more complete up front, but kept unreachable results until the end. On RAD Debugger, shrinking the buffer from 4 MiB to 1 MiB while retaining 256 slots caused 13 failed storage attempts and 10.1 MB of extra copying. Test both a slot limit and a byte limit. Always let the next required definition run even if a single body is larger than the queue.

This is a functional test of the [independent lowering prototype](ISOLATION.md). One child lowers at a time. The coordinator deliberately fills its buffer before moving the walk. These results measure actual stored bytes, counts and policy choices. They give no evidence of attainable worker utilization, speedup, memory bandwidth or startup cost. The [historical schedules](ONLINE.md) use a different input revision and time model.

## Direct lexical discovery

The [review](https://github.com/buster14a/buster/issues/5226#issuecomment-7801633660) suggested scanning existing token arrays with AVX-512. At [the current study pin](https://github.com/buster14a/buster/blob/560d650c9f636f49f7e87ac10687f62c8c5779d1/src/buster/compiler/lower.c#L33510-L33548) the far store packs one byte of kind per token and a dword only for kinds 0–15 and 142–255. A name's token position is generally different from its dword position.

[The scanner](observation/scanner.h) reads up to 64 kinds with a masked load. It identifies name lanes and dword-bearing lanes. BMI2 `pext` compresses the name mask to the dword positions. For each nonempty group of 16 dwords it reads just the indicated values, then gathers the corresponding words of the candidate bitset. It clears discovered names, including duplicates in a single gather. [The integration](observation/direct.h) handles lazy parameters, in-tile and separate arrays, and walks all definitions sharing a newly found name. It follows the closure only from actual roots. It never uses the scan to authorize publication.

| Direct scan, one per input | RAD Debugger | radbin | lnk |
|---|---:|---:|---:|
| Initial roots → provisional definitions | 82 → 2,353 | 23 → 608 | 51 → 1,652 |
| Kinds including lazy parameters | 1,413,991 | 310,667 | 477,821 |
| Dwords in those slices | 475,962 | 102,001 | 159,186 |
| Kind blocks / partial blocks | 23,439 / 2,479 | 5,266 / 713 | 8,496 / 1,831 |
| Identifiers / vector gathers | 394,251 / 41,495 | 82,366 / 8,907 | 130,621 / 13,899 |
| Distinct new names / duplicates in same group | 2,271 / 84 | 585 / 31 | 1,601 / 62 |
| Candidate bitset bytes | 8,636 | 4,124 | 4,416 |

Every discovery order matched the scalar expansion, including bad predictions. Every identifier in the visited slices was checked. The expanded inventory is still constructed for these assertions. A production scan would also need the definition index, root selection, list storage and lifetime management. These bitsets are indexed by **identifier**. The ready maps in the serial walk are indexed by **definition** and are much smaller.

All nine RAD cases and eight fixture cases produced the same objects as the normal driver. [Guard-page tests](observation/scanner-test.c) placed the kind, dword and candidate-map ends beside inaccessible pages. They covered lengths 0–257 in both representations, all 256 byte values, repeated names and a final dword touching the last valid address. All 33,024 tests matched the scalar source with and without address and undefined-behavior sanitizers.

The proposed scan budget of about 800,000 cycles on RAD Debugger would allow 34.1 cycles per kind block, or 19.3 per gather, **for the entire scan** including setup and the closure. These are two views of the same allowance. There is no measurement of the proposed 150 µs cost. The small marginal gain of exact discovery on the historical lnk trace is an additional reason to compare against completion hints.

## Waiting results under pressure

[The bounded trial](observation/pending.h) chooses a new authoritative ID from the walk. It detaches that result if already available. It refills up to K−1 waiting positions, reserving one for the current ID. It gives priority to confirmed names, in cursor order, and consults a separate suggestion map when none are left. An early attempt is allowed at most once per definition. Each attempt uses the frozen declaration image and the **then-current** section lengths. A directly required attempt uses the actual prefix. Only an accepted result can change the authoritative bitmap, symbol and section order or check-only queue.

* `ready` uses only roots and references from published results.
* `hints` adds undefined function names returned by earlier successful stored attempts, including speculative ones. It does not publish those attempts until selected.
* `names` adds the complete lexical closure. In the main matrix the scalar scan is used. The direct scan above supplies the same ordered set. The combined sanitizer build also uses the direct scan.

The coordinator touches a shared result area before use. Each waiting record includes the header, section bytes, symbols, identifier requests, relocations, check-only names, materialized declaration lists and spelling bytes. It stores no pointers into another process. Zero-fill contributes an extent. The wire format is local to this build. The collector, output, per-definition structures, process images and test bookkeeping are outside the waiting budget. The maximum stored size of a single attempted or required packet was **726,206 / 109,859 / 109,751 bytes**. This packet omits the earlier replay's detailed handle tickets and revision log, so its size is different.

When a packet will not fit, the coordinator discards it and stops filling for that step. The slot for the cursor remains available. A missed required job runs directly. Layout-sensitive results can still need another attempt, as in the [TLS reproducer](ISOLATION.md#three-failures-that-affect-the-design). Any leftover conjectures are released. Tests require the arena to return to zero with every stored byte recovered and every block returned exactly once.

The sanitizer run combined direct name discovery with bounded publication. All nine RAD cases matched their corresponding rows in the full matrix, and all twelve fixture cases passed.

### What changes with discovery policy?

The 135 RAD trials cover 45 settings for each unit. Each matched the ordinary object's bytes and the complete sequence of IDs, passes, check flags and text lengths. Twelve additional fixture trials exercised three block sizes, including an unreachable diagnostic, changed declaration clocks, aliases and the raw-relocation carry. The following rows use 256 slots, a 4 MiB contiguous arena and no preparation. There were no capacity drops or compaction copies here.

| Already held at selection, jobs / share of retained body tokens | RAD Debugger | radbin | lnk |
|---|---:|---:|---:|
| Committed references | 2,039 / 71.1% | 491 / 82.6% | 1,356 / 72.3% |
| Completion hints | 2,090 / 81.9% | 556 / 99.8% | 1,432 / 79.4% |
| Name scan | 1,933 / 58.7% | 493 / 94.4% | 1,110 / 65.0% |

These are hit rates for one forced ordering of the trial. A hit can require validation or layout replay. A miss can be an inexpensive job. The scan had a packet ready for every check-only job, but also held 52 / 42 / 56 unnecessary packets to the end. Those eat slots even when their byte cost is small. A no-eviction, lexically seeded window can therefore strand more useful work than a selective policy.

### What changes with allocation?

Three layouts use the same release rules. Best fit chooses the smallest free interval that fits. The sliding variant packs occupied intervals only when enough bytes exist in aggregate. The block variant scatters each result through a linked list of equal blocks. It maintains one 32-bit next index per block outside the cap, plus a separate ownership vector used only for assertions. In all variants the temporary collector and the publication copy are separate. A real design would try to write worker output directly into owned extents and consume those extents without staging a second copy.

| 64 slots, completion hints, 256 KiB waiting budget on RAD Debugger | Dropped attempts | Tokens in dropped attempts | Extra bytes moved for compaction | Peak rounding waste |
|---|---:|---:|---:|---:|
| Best fit | 38 | 237,032 | 0 | 0 |
| Best fit with sliding | 44 | 193,610 | 4,242,281 | 0 |
| 64-byte blocks | 39 | 191,698 | 0 | 2,387 |
| 256-byte blocks | 48 | 198,382 | 0 | 10,978 |
| 1,024-byte blocks | 35 | 204,754 | 0 | 38,437 |
| 4,096-byte blocks | 102 | 606,017 | 0 | 221,500 |

A 64-byte block costs another 6.25% for the index, a 256-byte block 1.56%. The largest block wastes most of the arena here. The exact attempted order changes with each drop. Do not rank layouts by packet count alone. With 256 slots, 1 MiB and sliding, RAD Debugger moved **10,103,271** extra bytes and dropped 165,316 tokens. At 256 KiB it moved **29,273,507** and dropped 787,346 tokens. For radbin and lnk even the 1 MiB case incurred zero drops and no slides at 256 slots. Start with a per-unit capacity experiment and keep large outputs outside small worker scratch.

In the table file, `stored` and `unpacked` count bytes copied into and out of the arena, including discarded guesses. `moved` is additional compaction. `peak_live` is the maximum sum of charged waiting bytes and simultaneously live packet sizes at save, load or retry. It excludes engine, allocator and metadata overhead. `full_head` counts selections requiring the direct path with all waiting slots full. `drop_tokens` records failed capacity attempts, `unused_tokens` records unrequested held results, and `retry_tokens` records actual layout retries. `peak_padding` excludes index storage. None is RSS.

## Why this matters for ELF

A [separate published profile at 44984253b](https://github.com/buster14a/buster-performance/blob/a8561e754b7179199b120aefd1c50d5dbc1a0f02/docs/measurements/wavefront-5238-elf-tables-2026-12-27/PROFILE.md) found the stock encoder already writes text to its final offset. No text-copy samples appeared. The measured cold mapped ELF stage took 2.066 / 0.189 / 0.326 million user cycles, of which section work took 0.535 / 0.008 / 0.009 million. Folding plus symbol and relocation packing accounted for 60.71% / 73.47% / 75.13% of that stage, respectively. These stage shares cannot price a new text copy. Charge each extra copy, fold and remap exactly once. Keep the final stock ELF pass on the coordinator until the review's threshold of 1% of **parallel wall time** for layout plus concatenation can be measured.

## Reproduce

Use the [same two pinned checkouts and headers](ISOLATION.md#reproduce). The commands run from `observation`. They do no performance measurement.

```sh
rev=560d650c9f636f49f7e87ac10687f62c8c5779d1
make -s scan-proof STUDY="$study" SRC="$study/next/compiler" REV="$rev" OUT="$study/refs/direct"
make -s pending STUDY="$study" SRC="$study/next/compiler" REV="$rev" OUT="$study/refs/bounded"
make -s pending-fixtures pending-run STUDY="$study" SRC="$study/next/compiler" REV="$rev" \
  PENDING_CASES='hints.64.256.slide.0 names.64.256.256.4 ready.16.1024.slide.0' \
  CFLAGS='-DDIRECT_NAMES -O1 -gline-tables-only -fno-omit-frame-pointer -fsanitize=address,undefined -fno-sanitize-recover=all' \
  OUT="$study/refs/bounded-sanitizers"
```

The five fields in a named case are release rule, slots including progress, waiting KiB, layout (`best`, `slide` or block size) and optional minimum declaration mentions. A one-slot control disables lookahead. The compiler source and normal driver do not include any of this code.
