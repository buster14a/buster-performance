# #5396 piece A: the bake deleted (A/B on the 9700X)

buster#5396 deletes the x86-64 encoder and the object writer. The bake (`bake-tables`, `test-baked-tables`, the
`buster_baked` section, the post-link step's bake and the start order's sealed segment for the baked tables and the
compiler's `.data.rel.ro`, #590 and #2886) existed only for the encoder's templates, so it goes first, in its own PR.
Product code changes only in placement: the compiler's `.data.rel.ro` is back in the RELRO segment, and the encoder's
templates (built on first use now) are in `.bss` rather than in a file-backed section.

- Base: `e89523b5` (main). Head: `0d54c906` (the PR's commit; its amend `d237b628` changes one test script only).
- Host: benchpress (Ryzen 7 9700X). `run.sh` builds both with `./build.sh --config Release` (CI's toolchain, lld's
  start order) under the lock, then runs `benchmark-link --linkers link-foreign`, `benchmark-foreign` and
  `benchmark-executable`, 5 interleaved rounds, each run under its own hold, the order alternating by round. All 30 runs
  exited 0 (`out/status.txt`, with both executables' SHA-256).
- `rows.awk` pairs rows by name and prints each row's median per arm and head/base: `rows.txt` (rows over 3% apart,
  then each benchmark's summary).

| benchmark | rows | median head/base | least | greatest |
|---|---|---|---|---|
| benchmark-link --linkers link-foreign | 60 | 1.0007 | 0.945 | 1.050 |
| benchmark-foreign | 8 | 0.9960 | 0.984 | 1.021 |
| benchmark-executable | 263 | 1.0033 | 0.667 | 1.143 |

benchmark-link's whole-process rows pinned to one thread, the steadiest, are all within 1.5% (0.986 to 1.011), with the
same page faults (163 for the small dynamic PIE on both). The rows past 3% are the wide-spread "its threads" and "8
lanes" rows of the small programs (min to max 2x within an arm) and benchmark-executable's sub-microsecond rows (0.27
to 0.80 us). Neutral.
