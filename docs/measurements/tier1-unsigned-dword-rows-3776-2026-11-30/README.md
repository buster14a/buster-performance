# Zen 5 rows for vcvtusi2ss/vcvtusi2sd from a dword (buster#3776), 2026-11-30

Evidence for [buster#3776](https://github.com/buster14a/buster/issues/3776): since buster#3167, Tier 1 folds a
single-use unsigned dword load into `vcvtusi2ss` or `vcvtusi2sd` (`VCVTUSI2SS_X_X_RM32`, `VCVTUSI2SD_X_X_RM32`) on the
targets that allow them, but `x86_zen5_rows.c` had no row for either form, so the folded record took cost ID 0. The
change adds their `MEMORY` and `MEMORY_INDEX` rows, measured here, and checks `x86_zen5_missing` on the fold's
expansion in `tier1_float_unsigned_dword_memory`.

## Revisions and binaries

- Base: buster `main` at `0d70e015fbb2df46f6f4d5fe4f08ac11ae2faac5`.
- Head: buster `a6cdaee8ff038f87c60d8ebaa4715e6e1305de4c` (tree `7c65504eff9858bf0c68215725a28716ffd9ab48`) on
  `claude/trusting-galileo-uaqgsh`.
- The measured build: the head's sources with the four rows still unmeasured (`U` values, zero masks), tree
  `7c60392f14f0b94dbf5ec693d7806e6b6f8a5997` (its `docs/x86-zen5.md` main's), built `BUSTER_HOST_ARCH=znver5
  BUSTER_DEBUG_INFO=0 ./build.sh --config Release` in a cloud container (CI's staged LLVM 23.1.4). That container's
  Xeon can't run a `znver5` build (its bake step failed), so `compiler.link` was shipped (sha256 checked at both ends)
  and baked on the 9700X with `compiler.link bake-tables compiler` inside the measurement's own hold, as
  `tier1-unsigned-qword-load-3767-2026-11-30` did. `9700x/zen5-run.log` prints both files' sha256.
- Cloud comparisons: native Release builds (`BUSTER_DEBUG_INFO=0`, the same toolchain) of base and head in a cloud
  container (an Intel Xeon with AVX-512); `cloud/objects.txt` has their sha256.
- Inputs (`cloud/inputs.sha256`, verified): the frozen corpus's `sqlite3.c` (`tools/ci/fetch-corpus.sh`), SQLite
  3.53.2's `test/speedtest1.c` and Lua 5.4.8, by the hashes the 9700X workflow pins, and `speedtest1-unity.c`, the
  unit `measure-tier1-programs` builds.

The 9700X run is pinned to CPU 2 under the host's lock (`exclusive.sh`), one hold. The log keeps only the lines the
script prints: the lock's waiting messages, which name other sessions' work, are left out.

## Zen 5 rows (`9700x/zen5-rows.sh`)

One `measure-x86-zen5 --missing --table` process measured the four rows without values. Each is the signed
`vcvtsi2ss`/`vcvtsi2sd` memory row's:

| Case | Latency | Throughput | Retired ops | Load extra | FP ops | Pipes |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `VCVTUSI2SS_X_X_RM32`, `VCVTUSI2SD_X_X_RM32` / `MEMORY` | 7.5 (1920) | 0.5 (128) | 1 (256) | 4.5 (1152) | 1 (256) | 32 |
| `VCVTUSI2SS_X_X_RM32`, `VCVTUSI2SD_X_X_RM32` / `MEMORY_INDEX` | 8.5 (2176) | 0.5 (128) | 1 (256) | 5.5 (1408) | 1 (256) | 32 |

The chain through the merge source (EVEX.vvvv) took 3.0 cycles, the address chain 14.0 (15.0 indexed) with its bridges,
the independent unit 0.50 cycles and one macro-op on the FP side. The same process printed every other row of the table
as committed: its `# table` section and the head's `x86_zen5_rows.c` differ only in the last row's trailing backslash
(`zen5-missing-table.txt`). The 2,135 rows share 221 IDs (`test-x86-zen5`): the four rows' values were already IDs.

## Tests

With the rows unmeasured, the head's `test-tier1-emit` failed at exactly the 8 folded expansions (2 precisions, 2 of
the 4 target-bit settings each, at the 2 address shapes) and passed every other check: the widening path's records
(`mov r32, m32`, `xorps`, `cvtsi2ss`/`cvtsi2sd` of the qword) have rows. With the measured rows, `test-x86-zen5`,
`test-tier1-emit`, `test-tier1-select`, `test-tier1-masks`, `test-tier1-pipeline`, `test-tier0`,
`test-x86-target-selection`, `test-tier1-schedule`, `test-tier1-allocation`, `test-baked-tables`, `test-tier1-cfg`,
`test-x86-encoder` and `test-x86-semantics` pass on the native build. `test-x86-zen5` built and ran the new cases'
fixtures there too.

## Generated code (`cloud/objects.sh`, `cloud/objects-post.sh`, `cloud/objects.txt`)

speedtest1's unit and Lua's 33 sources by `--tier1 -fno-asynchronous-unwind-tables -c` at `znver5`, `x86-64-v4`,
`x86-64-v3` and `x86-64`, and with `--tier1-schedule=post` at the two AVX-512 targets, by base and head: all 34 objects
are identical in every case. Neither program folds a dword into these forms: their only `vcvtusi2s*` is speedtest1's
one `vcvtusi2sd %rax,%xmm0,%xmm0`, the qword register form. Postallocation scheduling, which weighs these records by the rows, is
opt-in (`docs/tier1-scheduling.md`).

## Probes (`cloud/probes/`)

`probes.c` has five functions whose loads fold, 12 conversions from a dword in memory at both AVX-512 targets. Base and
head compile it to the same bytes at `znver5` and `x86-64-v4`, with the default schedule and with
`--tier1-schedule=post` (`probes.txt`). Without a row, the scheduler weighs such a record by its class (a conversion's
3 cycles and a load's 4: 7), against the rows' 7.5 and 8.5, which reorders nothing in these blocks.

## Limitations

- No run time was measured: no object of the programs or the probes changed.
- The objects were compared in the cloud with native builds, not the 9700X's.
