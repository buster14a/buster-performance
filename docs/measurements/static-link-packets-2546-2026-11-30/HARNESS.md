# Issue 2546 link-stage diagnostic harness

Archive note: the original harness explanation is preserved below. Its absolute paths describe the original workspace. Smoke output files are now under `smoke/`, measured binaries/caches are omitted, and the final campaign commands, archive extraction and published source identity are in `ENVIRONMENT.md`. The main `README.md` records the results and limitations.

This original C harness imports one genuine GCC-produced relocatable object, opens Buster's runtime snapshot, selectively imports the needed runtime members through `bind_begin_borrowed` and `bind_end`, checks the link, and writes a regular ELF executable through `executable_write`. It can exercise static, static PIE, and dynamic runtime paths with exactly the same input object. It is intended for the `buster-performance` repository, separate from the compiler implementation.

This harness measures selected internal stages. It does **not** measure a complete compiler invocation, C parsing or checking, process startup, or object-file reading. A fresh harness process supplies the fresh process address space; `--runs` supplies a comparison with the same work repeated in one process. Do not equate these stage totals with the issue's full-driver timings or with results from another CPU.

## Build provenance

The baseline source checkout is commit `cde94d260`. The local toolchain is official Clang 23.1.4, revision `7a941dfb2877a0b8cf30323fefa85ad019e0b0f5`. Both harnesses must use this exact source file and the same flags, changing only the included source checkout and output binary. These are the project's ordinary vector Release optimization, architecture, and language flags. The standalone harness includes the link modules in a single translation unit; it omits the full compiler driver and its startup registration.

```bash
source /workspace/scratch/99a551fac3d0/toolchain/env.sh
clang -O3 -march=x86-64-v4 -maes -mgfni -mvaes \
  -mavx512vbmi -mavx512vbmi2 -mavx512vpopcntdq -mavx512bitalg -mavx512vnni \
  -I/workspace/scratch/99a551fac3d0/buster-base/src \
  -fwrapv -funsigned-char -fno-strict-aliasing \
  -Wall -Werror -Wno-unused-function -fno-stack-protector \
  -DBUSTER_HOST_STATIC=1 -ffunction-sections \
  /workspace/scratch/99a551fac3d0/link-measure/fresh_link.c \
  -static -pthread -fuse-ld=lld -Wl,--gc-sections -lm \
  -o /workspace/scratch/99a551fac3d0/link-measure/fresh-link-base

/usr/bin/gcc -O0 -fno-builtin -fPIE -c \
  /workspace/scratch/99a551fac3d0/link-measure/hello.c \
  -o /workspace/scratch/99a551fac3d0/link-measure/hello.o
nm -u /workspace/scratch/99a551fac3d0/link-measure/hello.o
```

The fixture's only undefined symbol is `printf`. `-fno-builtin` preserves that call. Reuse this exact `hello.o` for baseline and head. For the head build change `buster-base/src` to `buster/src` and `fresh-link-base` to `fresh-link-head`. Compile one job at a time.

## Priming and invocation

Use a distinct cache directory for each binary. Snapshot identity includes the harness executable, so rebuilds require new priming. Priming is a separate process and is never reported as a measured row. The harness pins its only thread to the first CPU in its permitted affinity set by default; `--cpu N` selects a specific permitted CPU. Use the same CPU for all comparisons, with no overlapping measurement processes.

```bash
fresh-link-base --cache cache-base --kind static --prime
fresh-link-base --cache cache-base --kind static-pie --prime
fresh-link-base --cache cache-base --kind dynamic --prime

fresh-link-base --cache cache-base --kind static \
  --object hello.o --output hello-static-base --runs 1
fresh-link-base --cache cache-base --kind static \
  --object hello.o --output hello-static-base --runs 10

fresh-link-base --cache cache-base --kind dynamic \
  --object hello.o --output hello-dynamic-base --runs 1
fresh-link-base --cache cache-base --kind dynamic \
  --object hello.o --output hello-dynamic-base --runs 10
```

The commands above are examples relative to this directory. Use explicit absolute paths in recorded campaigns. Each measured iteration requires `SNAPSHOT_STATUS_LOADED`, no runtime error, and a mapped snapshot. An absent, outdated, or corrupt snapshot fails the invocation instead of reporting a fallback build as a measured link. The runtime may repair a stale snapshot before the harness detects this failure, but that invocation emits no valid data row.

The output must be a regular file. The writer may create a file on the first run and overwrite it on later runs. For matched overwrite comparisons, make one separate, ignored invocation for each output path before collecting samples, then check every retained row's `write_mode`. The current enum is `1` for in-place overwrite, `2` for creation, and `3` for replacement by rename. Retain the same path for each binary across fresh invocations. Do not run a generated executable concurrently with overwriting it.

## Timed stages and counters

Every row reports nanoseconds from `CLOCK_MONOTONIC`, minor and major page-fault deltas from `getrusage(RUSAGE_SELF)`, and process high-water RSS growth in KiB for four sequential stages:

| Stage | Included work |
| --- | --- |
| `open` | Static or dynamic runtime open, snapshot identity checks, snapshot mapping and validation |
| `prepare` | Reset/reuse mutable arenas; compute selective runtime capacity from the object's undefined globals; restore a writable copy of the object; initialize the link; import the object |
| `bind_check` | Borrowed runtime binding, closure import, `bind_end`, `link_check`, and static/dynamic executable-input preparation |
| `write` | Entry-symbol lookup and `executable_write`, including opening/mapping/writing the regular output file and the writer's checks |

`open_bind_write_ns` sums the three named stages and omits preparation. `all_stages_ns` includes preparation. Neither is full process wall time. Input file reading, initial object-capacity parsing, and undefined-name extraction happen once before the first timed stage. Reporting, snapshot release, final arena release, and output execution are outside the measured stages.

Fault-counter reads are outside the nanosecond interval. Fault deltas can include incidental faults from the timer/counter calls themselves. `*_hwm_growth_kib` is growth in process peak RSS; it is **not** current memory usage or per-stage allocation, and later stages often report zero after an earlier peak. Rows include selected atom, symbol, fixup and member counts, mapped snapshot bytes, output file size, write mode, and build ID to expose differing work.

`--runs N` remaps, validates, binds, checks, and writes anew on every iteration. It releases the runtime mapping after each row. Mutable arenas and their resident anonymous pages are retained and reset between iterations. Code, kernel file cache, and allocator state can therefore warm while timed operations remain identical. Object bytes are copied from immutable input before every write, avoiding carryover of patched relocations. Build ID and file size must remain constant across repeated links or the harness fails. The warm comparison does not retain the runtime mapping across iterations and should be described accordingly.

The process never starts worker lanes. A static executable is measured using the static runtime, a static PIE uses the static PIE runtime, and a dynamic executable uses the dynamic runtime. Static PIE is selected with `--kind static-pie`; all other arguments and timing stages are identical. There is no system-wide page-cache eviction, CPU-frequency control, hardware-counter measurement, or attempt to claim a cold storage cache.

## Correctness witnesses

After collecting samples, execute both resulting binaries externally and compare their output and exit status. Expected output is one line, `hello, buster`. Keep SHA-256 hashes of the ELF outputs as a stronger witness than file size/build ID alone. Compare hashes for fresh versus repeated links of the same version; compare baseline versus head only if byte equivalence is expected for the implementation under test. Output execution, hashing, ELF inspection, and witness comparisons are not timed.

Baseline and head smoke checks on the workspace's AMD EPYC Zen 4 host succeeded for static, dynamic and static PIE `--runs 3`. All six outputs executed successfully and printed the expected line. Baseline/head ELF outputs were byte-for-byte identical for each kind. Raw smoke rows and output witnesses are in `smoke-*.tsv` and `smoke-output-*.txt`. These smoke checks are not a performance campaign.

| Kind | Bytes | Build ID | SHA-256 |
| --- | ---: | --- | --- |
| Static | 699984 | `20fddd54f8f80a7d1f4ccf75ff64e30f` | `ef0ebeaa967e51a9b0ffe7931d023dce9b919baacb188820568afa0fabac7517` |
| Dynamic | 16488 | `1b9a159a366a74aab7af3d5348ff448c` | `af21c642f2c9c53e58cb122823549086dee02e7dbbf878e459b185c905ac8b04` |
| Static PIE | 706808 | `b05eaf9252a64677370f11f607ef8e85` | `f8952e91dbe7840947079eeeddc2141a424e2780a3ecdb69b6c17731df486b4d` |

At these smoke checks, the source SHA-256 was `0b2e3cde916e11bcee98534cd4ceb24e092695dad73df5610728d86d4f763093` and the input object's SHA-256 was `f28244471614f77dd5a581f362d984c6a9fe9c973e4471a3684010696a80977d`.

The host, compiler, source revision, object hash, harness hash, CPU affinity, environment (including `BUSTER_HUGE_PAGES`), output filesystem and write mode, cache paths, sequence of invocations, and raw TSV should accompany any retained timing results. Run baseline/head sequentially in a balanced alternating order to reduce drift; do not infer 9700X performance from this machine.
