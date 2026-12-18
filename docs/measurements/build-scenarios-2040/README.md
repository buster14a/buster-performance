# Stage 1 build scenarios, version 3

Version 3 ([buster#5400](https://github.com/buster14a/buster/issues/5400))
measures trees from after [buster#5396](https://github.com/buster14a/buster/issues/5396),
which deleted the post-link table bake, and after
[buster#5156](https://github.com/buster14a/buster/issues/5156), which deleted
the files version 2's leaf and checker cases edited. It has no bake option or
bake count: the observer rejects a post-link command with `-DBAKE=`, so a tree
from before #5396 needs version 2
([ae8d331e](https://github.com/buster14a/buster-performance/tree/ae8d331e8a2cbc3e6cd8f512b736d981d08d358b/docs/measurements/build-scenarios-2040)).
The checker cases become `unit-private` and `unit-shared`, `build-option`
switches debug information instead of the bake, the start-order selectors
are the two `main.c` ones the list still has, and the product check is
`--help`. Its observer also accepts Ninja 1.11's progress after a graph
regeneration, which leaves the regeneration out of the total.

This harness measures Buster's configured Ninja Release build for
[buster#2040](https://github.com/buster14a/buster/issues/2040). Both sides
use the same scenario, toolchain, linker, CPU list, job count and cache
mode. One invocation holds the Benchpress lock for one base/candidate
block. The result includes the observations for each side, including the
build commands and outputs, the checks and any incomplete coverage.

## Profiles

| Case | Author | Nightly | Predetermined input and control |
| --- | --- | --- | --- |
| clean-unity | Yes | Yes | Start with a configured tree and zero build outputs. Verify the executable runs. |
| no-op | Yes | Yes | Build once. Verify that the next build executes no edges and preserves the executable digest. |
| leaf | Yes | Yes | Append an emitted data marker to the standalone `floors_benchmark.c` unit. |
| shared-header | | Yes | Append a guarded emitted data marker to `host_isa.h`. |
| unit-private | Yes | Yes | Append the marker to `import_test.c`, which only the link unit includes. |
| unit-shared | | Yes | Append the marker to `test_process.c`, which the link and executable units include. |
| generated-input | | Yes | Swap the `main.c` selectors for `lane_threads_report` and `arena_limits_fix` in `BusterStartOrder.txt`. Regeneration must reorder the real functions, change the executable, and perform no compilation. |
| build-option | | Yes | Configure the same tree with `BUSTER_DEBUG_INFO=1`. Every unit recompiles with the new flags, the link and post-link step run once, and the output has `.debug_info`. |
| link-input | | Yes | Append an absolute symbol to the generated `start-order.ld`. The output must contain that symbol, with zero compiler commands. |

For each edited product, verify the expected topology and its edited
output, rebuild from empty with the same source and build paths, and
compare executable SHA-256. Restore the original input, rebuild and compare
the original digest, and verify a second no-op. A source checksum manifest
checks restoration of the archived files. A fresh cache-disabled clean
build checks its output with `--help`. A warm-cache clean build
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
bash "$harness/run.sh" verify "$work"
~~~

Preparation seals the profile, scenario, exact source commits and trees,
observer executable, file hashes, and complete file/link/mode inventories.
Verification rejects changed metadata, added or missing source entries,
changed link targets or file modes, and any pre-existing `_build` tree.
It also checks that the current harness matches the prepared version.
Preparation and verification work offline with the source commits already
present. Every prepared directory is consumed once; a failed block needs a
fresh preparation, including when its inputs were restored successfully.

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
this version. Cancellation terminates and reaps the command's descendants,
restores edited source bytes, and removes an incomplete side's active
executable. It does not rebuild during cleanup. SIGKILL or machine loss
cannot promise cleanup; the initially partial envelope and missing controls
prevent those interrupted records from qualifying as complete.

## Evidence

- `comparison.tsv` gives both sides' successful measured observations. The
  measured command is Ninja's `compiler` target, including any Ninja-driven
  graph regeneration. Initial CMake configuration, prewarming, restoration
  and clean-reference builds are outside the per-build timer. They are inside
  the bounded host work reported by `locked-block.usage.tsv`.
  `lock-occupation.tsv` separately records elapsed time from harness entry
  through the first final evidence seal, using Linux boot-time uptime at
  10 ms resolution. It includes preflight, worker execution and cleanup;
  its explicit exclusions are the final manifest refresh, lock waiting and
  the caller's cleanup/release. It is a lower bound on the external lock's
  full hold, not an invented acquisition/release measurement. The owner
  receipt identifies the hold. Preflight reduces the worker's remaining
  budget, and exhaustion during validation/sealing also leaves the block
  incomplete.
- Wall time is monotonic elapsed time. User and system time are Linux
  `wait4` accounting for the command and its waited-for descendants.
  Memory is maximum individual-process RSS in KiB. It does not measure the
  system's aggregate memory or page cache.
- `measured.work.tsv` counts finished Ninja edges, all compiler-driver
  invocations visible in those edges, separate `-c` compilation and
  compile-and-link tool requests, the stage 1 link, and post-link commands. A stage 1 link is also one compiler-driver
  invocation. Compiler probes hidden inside CMake regeneration are outside
  this command-trace count. Cache hits remain driver requests; they are
  never reported as cold compilations.
  `compile_output` entries identify the compiler's `-o` outputs, including
  bitcode and partition objects where enabled. `rebuilt-objects.txt`
  includes the object outputs in Ninja's new log rows, including joins.
  The trace is authoritative for edge and command counts. Log rows are
  compared by content so log compaction does not change the counts.
  Malformed or unfinished traces, ambiguous response-file invocations and
  duplicate output identities fail instead of silently undercounting.
- `plan.log` has the dependency invalidation reasons from the separate
  Ninja dry run. The dry-run plan may stop at graph regeneration. The
  measured trace and updated outputs show the work that actually occurred.
  `inspect-plan` permits a dry run to stop after regeneration; `inspect`
  requires the executed trace to finish. A planned command is never counted
  as executed merely because it appears in the dry run.
- The BMF v1 manifest seals the receipts with sizes and digests. Tool
  versions and binary hashes, source commits and trees, the host snapshots,
  the cache mode and the core allocation accompany the result. Keep clean,
  incremental and cache-mode observations separate. Store raw native
  results in buster-performance.

## Offline validation and reporting

From a Buster checkout containing the v2 reader:

~~~sh
bash tools/performance/build.sh
build/performance/build-work report /absolute/path/to/manifest.bmf.json
~~~

The first-party C reader verifies BMF resource sizes/hashes before reading
the observations. It cross-checks the source commits and trees, profile,
scenario, configuration, core allocation, cache mode and budget. A complete
pair requires successful measured commands, zero-work controls, product
checks, clean-reference equality where required, source restoration,
executable digests, and both completion markers. Warm-cache results also
require actual cache hits. Truncated, altered, failed, timed-out or mismatched
receipts report `invalid_incomplete`; an identified plan without observations
reports `not_measured`.

Valid pairs report absolute wall/CPU/RSS values, signed candidate-minus-base
deltas, command counts, dirty dependency reasons, and complete output/object
identities. Percent changes are unavailable when the base is zero. Every
single-pair timing verdict is `inconclusive`, with `promotable: false`, even
when its descriptive delta is large. This is separate from the calibrated
`time-runs-v2` comparison reader; neither format impersonates the other.

Run `bash test.sh` with clang, CMake, Ninja, Git and jq for hosted qualification.
The C fixtures exercise all nine scenarios on a tiny original CMake/Ninja
graph, including real output changes, clean references, no-op/restoration,
tampered preparations, stale binaries and failed builds. Observer tests also
check process exit/cancellation and descendant cleanup. These are functional
tests, not Buster build timings. A sealed fixture is explicitly marked
`synthetic_example`; its values provide no performance evidence.

The native A/A receipts already under `qualification/` belong to version 1
and remain historical evidence for that version. They are not relabeled or
accepted as version 2 or 3 qualification. Version 2 changed the generated-input
mutation and receipt contract and needs fresh native records for any native
timing claim. The author and nightly inventories remain four and nine cases,
respectively; qualification checks their exact definitions.
