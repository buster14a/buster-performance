# Keep two-register stack copies scalar

Small record copies generated substantially faster long hashes in unmodified xxHash 0.8.3. The first implementation also slowed the small-input path. In its multiply-and-fold helper, the SysV call returned a pair in RAX and RDX. The caller wrote them to two adjacent stack words, then loaded both immediately with one 16-byte MOVDQU. The refined compiler uses two scalar copies for a local-to-local, 16-byte, register-class aggregate. Native vector temporaries and indirect record copies still use full-width moves. The fixed helper’s disassembly shows the two eight-byte loads. [Original and final assembly](fold64.s) · [Final compiler revision](https://github.com/buster14a/buster/commit/090dd4116889657b55fb92922af1662702d4dba8)

| Upstream XXH3 SSE2 on frozen SQLite source | Main | First PR revision | Final PR revision | Identical main copy |
| --- | ---: | ---: | ---: | ---: |
| 12 long seeded hashes, median ms | 294.883 | 96.721 | 98.526 | 294.993 |
| 65,536 short hashes, median ms | 8.106 | 11.779 | 8.492 | 8.200 |
| Long user instructions | 1,539,495,156 | 1,417,166,290 | 1,417,166,513 | |
| Short user instructions | 100,132,098 | 96,922,534 | 99,062,224 | |

The isolated final change ran the long workload 2.99× as fast as main. The short-workload median remained 4.8% above main, compared with 45.3% for the first revision. All return values were checked against upstream’s scalar implementation built with pinned Clang. The ordinary final Buster compiler also passed all 49,948 upstream sanity checks. The native optimized compiler emitted the identical xxHash object. [Workload, input and complete upstream checks](https://github.com/buster14a/buster-performance/tree/586e0f90d3a6199f437c5c944e2a83c396fed947/docs/measurements/tape-vector-addressing-2026-12-03) · [Individual samples](xxhash-samples.tsv) · [Raw counters](xxhash-raw-perf.txt.gz) · [CPU state](xxhash-host-load.txt.gz) · [Artifact hashes](xxhash-artifacts.tsv)

All six variants, including the original and final combined campaigns as additional controls, ran on the locked Ryzen 7 9700X. A balanced six-order Williams design ran twice, with a warmup for each variant. The compiled short and long drivers checked the same scalar oracle outputs throughout. CPU 2 ran every timed child with the performance governor and the existing monotonic raw process timer.

## Original record workloads on the final revision

| Workload | Main median ms | Final median ms | Main copy ms | Main user instructions | Final user instructions |
| --- | ---: | ---: | ---: | ---: | ---: |
| gather-64 | 4.444 | 3.209 | 4.453 | 62,867,208 | 46,057,221 |
| merge-24 | 2.394 | 2.105 | 2.398 | 54,511,294 | 50,308,797 |
| gather-24 | 2.406 | 2.194 | 2.411 | 40,852,696 | 36,650,200 |
| merge-64 | 3.762 | 2.884 | 3.760 | 76,525,804 | 59,715,818 |
| gather-8 | 1.642 | 1.646 | 1.639 | 27,855,752 | 27,855,753 |
| merge-8 | 1.778 | 1.773 | 1.777 | 45,716,850 | 45,716,850 |
| sqlite | 121.582 | 121.275 | 121.503 | 1,672,909,102 | 1,672,886,436 |

The 64-byte gather ran 1.38× as fast and the merge ran 1.30× as fast. Both 8-byte controls produced byte-identical objects. All seven workloads used the same source, inputs, CPU and hash checks as the first qualification. Each included a warmup and 12 measurements per variant. The guarded oracle again passed 23,120 disjoint copies and 23,120 self-copies across all 80 sizes. The new permanent fixture passes and returns a 16-byte integer pair and a native vector through separate calls. Its result matched Clang at -O0 and -O2. The final isolated compiler passed 117 tape fixtures over four windows, 208 intentional refusals and the DWARF/GDB checks. [273 observations](benchpress/samples.tsv) · [Raw counters](benchpress/perf.txt.gz) · [Host load](benchpress/host-load.txt.gz) · [New fixture](fixture.c) · [Existing guarded oracle](../guard.c)

---
Agent session: 6b10a339-cc48-83eb-b530-cc5ac6960050 (Codex thread ID, no share URL is exposed)
Model: OpenAI / GPT-6
