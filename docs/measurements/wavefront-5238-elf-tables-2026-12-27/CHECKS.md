# Checks on the table writer

[The patch](https://github.com/buster14a/buster/compare/44984253b78fc8c52df1d770e010955903999858...7c257cc580ce3e6d83568a3b84174d7b3c8df053)
changes a single file. The staged [production build](logs/head-production.log) and [sweep](sweepcc/revisions)
use tree `5e80db9278738ea30ed61b58ba70de575f1fd97d`. See the [reproduction commands](REPRODUCE.md).

## Byte parity

All inputs are pinned and hashed by the same corpus table as the sweep. The issue's 1,374
objects are SQLite, shell, the three RAD units, 33 Lua units and 1,336 musl units. The additional
220 cases bring the total to 1,594 per driver and path. Each cell below represents 1,594
nonempty objects compared by SHA-256 list and byte for byte with `diff -qr`. The hashes link
to the matched base list. No flags that change the programs were used to stabilize timestamps.

| Driver | Mapped tmpfs | Slab on btrfs | Command log |
|---|---:|---:|---|
| buster-cc | [1594/1594](parity/cc.mapped.sha256) | [1594/1594](parity/cc.slab.sha256) | [cc](logs/head-parity-cc.log) |
| buster-opt -O2 | [1594/1594](parity/opt.mapped.sha256) | [1594/1594](parity/opt.slab.sha256) | [opt](logs/head-parity-opt.log) |

On the first attempt the timing check stopped the run before comparing objects because
lnk expands `__TIME__`. For each successful comparison, the corrected check verified the
two builds finished in the same wall-clock second. The two paths ran at different times,
so lnk differs **between** paths as expected. No object differs **between revisions**
for any one driver and path. The [undefined-symbol lists](undefined/) from `nm -u`
on the production objects also match for buster-cc, buster-opt and buster-wf.

## Local checks

* [The Release build and check-call-graph](logs/release.log) succeeded with Clang 23.1.4.
* [single_return, style and wf_host_isa_test](logs/static.log) reported zero violations
  and passed 4,087,520 comparisons of 248 operations against AVX-512 hardware.
* [Guard pages](logs/guard-head.log) follow the relocation input, remap, output and
  source strings. The [cases](scripts/guards.c) cover every remainder, high-bit section
  tags, invalid indices, omitted symbols, signed addend extremes, repeated patch sites,
  displacement overflow, and source, pool-ID and raw names of length 0 to 258. Both
  v3 and Zen 5 builds passed, including [ASan + UBSan and MSan](logs/guard-san.log).
* I also [checked the guarded cases](logs/guard-merged.log) on the clean merge tree with
  main at `560d650c9` after #6506 changed the engine layout. The time comparisons stay
  on the stated head and its merge base.

## Default gates

All 14 default `wf_gates` gates passed on benchpress with `--arch vector`. Each of the
following logs starts with the same staged Git tree.

* [build through opt](logs/head-gates.log) includes 1,837 units in objcheck, fault
  injection, and the linked SQLite, Lua and RAD tests. The wrapper stopped during san
  at its 120 s limit.
* [san](logs/head-san.log) passed in a separate run. The wrapper then tried to remove
  a directory already removed by the passing gate. [Reproduction](REPRODUCE.md)
  covers the cleanup fix and the separate invocations.
* [cxx and calls](logs/head-cxx.log) include the C++ fixtures and generator under
  ASan and UBSan. All 2,700 calling-convention signatures gave the expected verdicts.
  There were 32 listed differences in base and nine each on v3 and v4.

The machine has no `qemu-x86_64`, so the build gate skipped startup on CPUs without
AVX-512. Running both implementations on the same host checks a different property.

The [v3 build and wf_host_diff](logs/head-v3.log) passed. Comparing the Zen 5 and v3
versions produced byte-identical results on 56 -O0 and 29 -O2 objects, 16 diagnostics,
20 C++ token streams and seven C++ declaration listings. All three `--host-tier=zen5`
refusal checks and the comparison tool's self-test passed.

Two optional gates passed on the same vector tree. [TSan](logs/head-tsan.log)
covered the pipeline on SQLite, Lua and raddbg. [MSan with origins](logs/head-msan.log)
covered the self-test, SQLite, Lua, raddbg, musl, c-testsuite, value and preamble pool
fixtures.
