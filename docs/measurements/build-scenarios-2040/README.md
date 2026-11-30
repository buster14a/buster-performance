# Stage 1 build scenarios, version 1

This harness measures Buster's configured Ninja Release build for
[buster#2040](https://github.com/buster14a/buster/issues/2040). Both sides
use the same scenario, toolchain, linker, CPU list, job count and cache
mode. One invocation holds the Benchpress lock for one base/candidate
block. The result includes the observations for each side, including the
build commands and outputs, the checks and any incomplete coverage.

## Profiles

| Case | Author | Nightly | Predetermined input and control |
| --- | --- | --- | --- |
| clean-unity | Yes | Yes | Start with a configured tree and zero build outputs. Verify the executable and its baked tables. |
| no-op | Yes | Yes | Build once. Verify that the next build executes no edges and preserves the executable digest. |
| leaf | Yes | Yes | Append an emitted data marker to the standalone `tier1_model_measure.c` unit. |
| shared-header | | Yes | Append a guarded emitted data marker to `host_isa.h`. |
| checker-private | Yes | Yes | Append the marker to `c_checker_driver_test.c`. |
| checker-shared | | Yes | Append the marker to `c_checker_test.c`. |
| generated-input | | Yes | Add a fixed selector to `BusterStartOrder.txt`. Ninja regenerates the lld linker script, which must contain the new selector. |
| build-option | | Yes | Configure the same tree with `BUSTER_BAKE=0`. Only post-link finalization runs and the output equals the linked, unbaked ELF. |
| link-input | | Yes | Append an absolute symbol to the generated `start-order.ld`. The output must contain that symbol, with zero compiler commands. |

For each edited product, verify the expected topology and its edited
output, rebuild from empty with the same source and build paths, and
compare executable SHA-256. Restore the original input, rebuild and compare
the original digest, and verify a second no-op. A source checksum manifest
checks restoration of the archived files. A fresh cache-disabled clean
build checks its output with `test-baked-tables`. A warm-cache clean build
also has a cache-disabled clean reference.

The supported timed graph is the project’s unity Release configuration
on Benchpress with LLD, debug info off and automatic parallel code
generation. Buster has no non-unity compiler configuration. The standalone
translation units already present in its unity graph remain in scope.
The hosted producer exercises data-only C, IR, expected output, catalog
and added-case edits against an already built compiler. Its paired runtime
tests check whether the product observes fixture changes. These controls
consume no 9700X time.

The default mode disables the compiler launcher. Use `warm-ccache` for
a separate clean-unity experiment only. The harness primes a private
ccache with the same source and build paths, removes the build outputs
from the active tree, and reports ccache counters alongside Ninja's
compiler driver requests. The launcher applies to CMake C compile rules.
Custom code-generation commands bypass it. The clean starts with empty
build outputs in both modes. Kernel page-cache state is uncontrolled.

## Prepare and execute one block

From a Buster checkout containing the two trusted commits, use the copy of
this harness pinned by Buster. List cases with `bash "$harness/run.sh"
profile author` or `profile nightly`. Prepare one directory per case and
side order. Run preparation outside the Benchpress lock, before requesting
each hold.

~~~sh
bash "$harness/run.sh" prepare author leaf "$work" "$base_sha" "$candidate_sha"
~~~

Put the prepared directory and pinned harness on Benchpress with their
contents intact. On Benchpress, stage the Buster toolchain before the
campaign and put its pinned CMake, Ninja, Clang and LLD on PATH. Use a new
output directory for each block. The CPU list below is an example of four
physical cores; consult the CPU topology for the allocation on the host.

~~~sh
EXCLUSIVE_OWNER=build-scenarios-2040 EXCLUSIVE_TITLE='Build scenarios' \
EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/2040 \
    ~/buster-fast-bench/exclusive.sh bash "$harness/run.sh" \
    block "$work" "$evidence/author-leaf-01" 2,3,4,5 4 480 base-first disabled
~~~

Run subsequent pairs with the reverse order on fresh prepared trees. A
nightly campaign uses the nightly list with exact protected-main revisions
and leaves time for the existing nightly inventory. Stop starting pairs
when the remaining window cannot fit another block. An expired or failed
block is partial, with an invalid/incomplete verdict even when one side
finished. Retry it in a new directory with the same inputs. Preserve the
original attempt. One pair is descriptive and carries an inconclusive
timing verdict. No build timing budgets or A/A thresholds are supplied by
this version.

## Evidence

- `comparison.tsv` gives both sides' successful measured observations. The
  measured command is Ninja's `compiler` target, including any Ninja-driven
  graph regeneration. Initial CMake configuration, prewarming, restoration
  and clean-reference builds are outside the per-build timer. They are inside
  the bounded host work reported by `locked-block.usage.tsv`. The lock-owner
  receipt gives the acquisition time. Wrapper preflight and evidence sealing
  are outside the worker timer.
- Wall time is monotonic elapsed time. User and system time are Linux
  `wait4` accounting for the command and its waited-for descendants.
  Memory is maximum individual-process RSS in KiB. It does not measure the
  system's aggregate memory or page cache.
- `measured.work.tsv` counts finished Ninja edges, compiler-driver compile
  requests, the stage 1 link, post-link commands and requested table bakes.
  `compile_output` entries identify the compiler's `-o` outputs, including
  bitcode and partition objects where enabled. `rebuilt-objects.txt`
  includes the object outputs in Ninja's new log rows, including joins.
  The trace is authoritative for edge and command counts. Log rows are
  compared by content so log compaction does not change the counts.
- `plan.log` has the dependency invalidation reasons from the separate
  Ninja dry run. The dry-run plan may stop at graph regeneration. The
  measured trace and updated outputs show the work that actually occurred.
- The BMF v1 manifest seals the receipts with sizes and digests. Tool
  versions and binary hashes, source commits and trees, the host snapshots,
  the cache mode and the core allocation accompany the result. Keep clean,
  incremental and cache-mode observations separate. Store raw native
  results in buster-performance.

Run `bash test.sh` with cc and Ninja for the observer qualification.
