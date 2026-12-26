# Wavefront 0C on one Ryzen 7 9700X thread

**Research handoff, 26 December 2026.** See [the ranked findings](RESULTS.md). No architecture tested here achieved 10× across the suite. The best complete fresh-process comparison, Folio, is 1.0442× by summed time across eight projects and 1.0522× on Lua, musl and c-testsuite together. It is effectively neutral in batches. The result is a basis for a focused experiment, not permission to ship a rewrite. The alternative designs and the universal feasibility question remain open.

The reference is [main as fetched at the start](https://github.com/buster14a/buster/tree/1ddb37edc713020b4f1896cc5f138817dfd163ff). Later changes on main are outside the paired comparison. Parent [buster#4961](https://github.com/buster14a/buster/issues/4961) tracks the work. The research stopped at the requested handoff. The final exclusive run ended at 17:12:35 UTC. No more runs were submitted and no lock is being held for this work.

## Read the evidence

1. [Audit of main, earlier designs, rejected paths and published measurements](AUDIT.md).
2. [Measured costs, launch and output controls, and conditional limits](LIMITS.md). The [metric table](tables/metrics.tsv) gives full normalization. [Costs](tables/costs.tsv), [stages](tables/stages.tsv), [DRAM](tables/dram.tsv) and [operands](tables/operands.tsv) distinguish PMU events from modeled traffic.
3. [Competing designs](DESIGNS.md), [diffs](patches) and [source](lab). These are isolated overlays for a disposable build tree. No part of this record changes the production compiler.
4. [Measurement protocol](METHOD.md), [correctness and counterexamples](CORRECTNESS.md) and [C and ABI checks](VALIDATION.md). Known failures still exist. Follow [#6486](https://github.com/buster14a/buster/issues/6486) for the declarator boundary and [#6517](https://github.com/buster14a/buster/issues/6517) for short FIFO reads.
5. [Build instructions](BUILD.md) and [statistics replay](ANALYSIS.md). The final replay reproduced all 85 table files byte for byte. Clean builds verified the [346 binary hashes](data/rebuilt.sha). Use [the 26 successful exclusive receipts](data/holds.tsv) to distinguish completed work in [commands](commands) from prepared experiments.

## How to recover the complete record

Start at the root of `buster-performance`. The branch keeps small files and a manifest for larger raw evidence. Use a disposable checkout. Fetch the named source commit if it is missing, then restore just the archived paths into the working tree. Verify [the checksums](SHA256SUMS) before doing any analysis.

```bash
set -euo pipefail
d=docs/measurements/wavefront-4961-strict-10x-2026-12-26
while read -r rev; do
    if ! git cat-file -e "$rev^{commit}" 2>/dev/null; then
        git fetch origin "$rev" --no-tags --depth 1 --filter=blob:none
    fi
    while IFS= read -r path; do
        git restore --source "$rev" --worktree -- "$d/$path"
    done < <(awk -F '\t' -v r="$rev" '$4==r{print $1}' "$d/ARCHIVED.tsv")
done < <(awk -F '\t' '!/^#/ {print $4}' "$d/ARCHIVED.tsv" | sort -u)
(cd "$d" && sha256sum --quiet -c SHA256SUMS)
```

## Where to resume

* Start with a new private work directory, a fresh claim, the pinned toolchain and the same inputs. Use only one 9700X exclusive hold at a time. Confirm identical objects, work counters and the seven symbol offsets within every arm pair. The measured 3232-byte pad replaces a collided 3168-byte one. Do not mix pins or compare across different batch reuse policies. Re-test a finalist against the then-current main in a distinct experiment.
* **First unfinished pair** is [Region in fresh processes](unrun/region-cold.cmd). Its native and independent data are included. The [prepared index](unrun/index.tsv) then covers Weave and Berth, preprocessing, direct emission, vector lowering, parsing and memory alternatives. The index lists 33 individually prepared shell commands with expected files. These are syntax-checked templates, never performance results. They have no scheduler. `EXCLUSIVE_OWNER` and `EXCLUSIVE_LINK` must identify the new session. Run one command from the new campaign directory using `bash` only after satisfying the host's current rules. Capture its combined output, exit code and timestamps. Copy the expected files back to a separate analysis tree. Keep the original record immutable.
* The initial feed coverage fields, chronological reuse analysis, second lightweight I/O control, some candidate PMU groups and the design-specific reach reports are incomplete. Missing fields are not evidence of zero cost. Use [the analysis commands](ANALYSIS.md) after collecting the matching raw files. For list-mode jobs both the native and independent names matter. Avoid adding a partial design to the three-mode ranking.
* Confirm Folio independently with more repetitions, fresh executable copies, swapped order and fresh output destinations. Isolate the bucket directory from the root layout with all four combinations. Check per-unit effects and RSS, particularly dense member lookups, growth through includes, undo and reset. The user required equivalent work, complete language and ABI behavior, one thread and no reuse of compilation results. New runs must meet those same constraints. Do not call a local fixture pass, a stage-only projection, a no-op executable or a version that skips a definition a throughput gain.
