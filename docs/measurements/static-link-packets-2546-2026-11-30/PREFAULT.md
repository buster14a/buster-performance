# Actual staging-buffer population prototype

**Final decision: rejected; not part of the published packet implementation.** Campaign 2 found small fresh static/static-PIE gains, mixed warm results, and about 1.1 µs additional warm dynamic total. The main README and `campaign-prefault-summary.tsv` retain those results. The notes below preserve the original isolated experiment and capability/fallback evidence. Referenced scratch output witnesses are retained under `smoke/` in this record; the reproducible source overlay and binaries are omitted.

This is an isolated experiment based on committed source `f6648e5918e0b40e1487186b2a4409956be2c649`. The source was exported with `git archive` into `prefault-source/src`; the main checkout was not edited. `staging-prefault.patch` records the sole source change, in `src/buster/compiler/executable_impl.c`.

`fresh-link-prefault` was compiled from the unchanged `fresh_link.c` and exactly the baseline/head compiler flags in `README.md`, with the include root changed to `prefault-source/src` and the output name changed to `fresh-link-prefault`.

## Scope and lifetime

After the existing successful allocation of a staged chunk, the prototype advises only the base-page envelope intersecting that allocation with `MADV_POPULATE_WRITE`. It never populates the arena's capacity, commit growth reserve, maximum possible chunk size, or future chunks. At most the two partial boundary pages also contain adjacent scratch bytes, because the kernel interface takes pages.

Each call of `executable_chunks` owns a local page-end high-water for that lane. Chunk scratch returns to the same mark, so later chunks advise only additional pages if their actual staging allocation grows. The mark resets for the next writer invocation. This adds at most one advice call per new page-end high-water per lane per write; it does not add persistent state to `Arena`, `ThreadContext`, or a buffer whose storage may be released/recycled. A repeated warm write will advise its first staging allocation again, and the timing comparison must include that cost.

The original chunk staging, patching, hashing, writing, arena reservation, and release behavior remains in place. There is no global prefaulting and no new allocation. A missing `MADV_POPULATE_WRITE` declaration builds the original behavior. A failed or partial advice operation is ignored; the subsequent existing staging writes fault in any pages still absent. The high-water still advances after a failed advice attempt so this optional optimization does not repeatedly invoke an unsupported operation for the same pages.

## Usage and witnesses

All three runtime kinds have been primed in separate processes for the prototype binary under `cache-prefault/`. Regular outputs already exist:

```bash
./fresh-link-prefault --cache "$PWD/cache-prefault" --kind static \
  --object "$PWD/hello.o" --output "$PWD/hello-static-prefault" --runs 1
```

The corresponding `dynamic` and `static-pie` output names follow the same pattern. The smoke files are `smoke-prefault-KIND.tsv`, `smoke-prime-prefault-KIND.txt`, and `smoke-output-prefault-KIND.txt`.

For all three kinds, `--runs 3` passed the stable-size/build-ID checks. Each generated ELF was byte-identical to the head harness output, executed successfully, and printed `hello, buster`. SHA-256 witnesses are in `prefault-sha256.txt` and match `README.md`.

`deny_populate.c` is a test-only launcher that installs a process-local seccomp filter returning `EINVAL` specifically for `madvise` with `MADV_POPULATE_WRITE`, then executes its argument. It permits other calls, including other advice operations. This emulates an unsupported advice operation without modifying the measured executable or system settings:

```bash
./deny-populate ./fresh-link-prefault \
  --cache "$PWD/cache-prefault" --kind static \
  --object "$PWD/hello.o" --output "$PWD/hello-static-fallback" --runs 3
```

The same forced-fallback check passed for dynamic and static PIE. All fallback ELF outputs were byte-identical to the head outputs and executed with the expected line and exit status 0. Witnesses are `smoke-fallback-KIND.tsv` and `smoke-output-fallback-KIND.txt`.

The first static-write smoke row recorded 92 minor faults for both normal and forced-fallback execution. The direct capability probe below explains this: the kernel charges population faults to `ru_minflt` even when advice causes them. A balanced timing comparison should decide whether the advice pays; these smoke rows were only correctness checks and should not be used to claim a speedup. No multi-lane timing or correctness campaign was performed for this prototype.

## Direct advice capability witness

After the first baseline/head campaign, `populate_probe.c` was compiled with `/usr/bin/gcc -O2 -Wall -Werror` into `populate-probe`. It maps 256 KiB anonymously with read/write protection, applies `MADV_NOHUGEPAGE` to match small scratch pages, measures resource usage, attempts population before any data access, then writes one byte to each 4096-byte page and measures resource usage again. All modes verified the same 64-page byte-sum witness, 5760, and recorded zero major faults.

| Mode | Population return | Errno | Minor faults during advice | Minor faults during first writes |
| --- | ---: | ---: | ---: | ---: |
| Normal | 0 | 0 | 64 | 0 |
| No-advice control | Skipped | 0 | 0 | 64 |
| Forced unsupported advice | -1 | 22 (`EINVAL`) | 0 | 64 |

The normal return value and absence of subsequent first-write faults establish that `MADV_POPULATE_WRITE` works on this host. The forced-failure row also verifies that the test-only `deny-populate` launcher actually rejects this operation. Aggregate minor-fault counts remain equal because the successful advice moves page population into the advice call, and both are inside the writer-stage interval.

Retained raw outputs are `populate-probe-supported.txt`, `populate-probe-control.txt`, and `populate-probe-forced-fallback.txt`. Their cumulative before/after `getrusage` values and peak-RSS growth are preserved alongside the deltas. These are capability/correctness observations, not timing measurements.
