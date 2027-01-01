# Reproduce the 00162.c result

## Offline, from this record

Keep the five sibling [#7187 records](../relink-qualification-7187-2027-01-01/REPLAY.md) from [f9debacd24](https://github.com/buster14a/buster-performance/commit/f9debacd24a160b21bbf7d67d027861209cfe9d1) beside this directory. They are shared-lexer, shared-lexer-readiness, directive-helpers, startup-00129 and relink-qualification, all with the suffix `-7187-2027-01-01`. Use a C17 compiler, Bash, GNU Make, coreutils, awk, grep, sed, patch and diff.

```sh
make -s replay
make -s replay REQUIRE_PASS=1
```

The first command must succeed and print **STOP at block-00**. The second must fail because the candidate lost. Neither runs a compiler under test. The [inventory](SHA256SUMS) covers every other file in this directory.

* [Freeze checks](Makefile) reconstruct both panels and the absolute launch-list hashes, check the source and binary pins and test the five vetoes and the optimized guard. [The original replay](../relink-qualification-7187-2027-01-01) can be checked separately with `make -s replay` there.
* [Diagnostic checks](diagnostics.mk) apply both patches, check the selected symbol order, before/after hashes, separate build receipt, all six diagnostic holds, breakpoint matches, historical distributions, and [216 launches](events.tsv). [The reader](trace.c) checks each perf event stream against [the image map](sites.tsv) and the t5-to-t6 and t5s-to-t7s window comparisons. The optimized t6s and t7s maps must match exactly after the arm column.
* [Decision checks](verify.mk) verify the hardware seal, placements, copy identities, balanced positions and order, child and launcher receipts, table and stopping point. [The reader](decide.c) returns 0 for pass, 1 for an increase or lost guard and 2 for invalid data. [Independent numeric sorts](copies.mk) reconstruct both middle values, every copy median, difference and paired sign count. [Damage tests](negative.mk) run on private copies after the original checksums pass.
* [Historical tables](history.mk) reconstruct pad-specific counts from the pinned raw data. The position table subtracts each Trial 4 median on the 220-file list from the same program, pad, level and source on the previous 350-case panel. It separates the first input in each panel list from the rest. No adjustment enters a decision.

## Rebuild the binaries

Use Debian 13 and upstream LLVM 23.1.4 as in [the pinned replay](../relink-qualification-7187-2027-01-01/REPLAY.md). Set `BUSTER` to an absolute path to the Git checkout containing `f52284f6477a5f5e152c898d10e7bf29f80410f1`, `PACKAGES` to the [exact packages](../directive-helpers-7187-2027-01-01/build/packages.sha256) and `WORK` to an absolute, empty scratch directory. The [package notes](../directive-helpers-7187-2027-01-01/REPLAY.md) distinguish two glibc archives sharing one filename. Use the private sysroot. No change to the host runtime is required. Put the pinned Clang and LLD first on PATH. Use the owner's core queue per build where present.

Start in this record and run the pinned replay sections **Build the exact six programs** and **Rebuild the probes and stage** from the sibling record, through the comparison of `controller.sha256`. Stop before `install-images`. Confirm that all 48 original executable hashes and both audit tables match. Then use the same build directory.

```bash
set -euo pipefail
export LC_ALL=C SOURCE_DATE_EPOCH=1700000000
unset CPATH C_INCLUDE_PATH CPLUS_INCLUDE_PATH
r=$PWD
cd "$WORK/images"
make -sf "$r/build/relink.mk" SYSROOT="$PWD/sysroot" relink verify
make -sf "$r/build/audit.mk" | cmp - "$r/build/changes.tsv"
make -sf "$r/build/branches.mk" | cmp - "$r/branches.tsv"
make -sf "$r/build/map.mk" | cmp - "$r/sites.tsv"
make -sf "$r/build/high.mk" | cmp - "$r/high.tsv"
cd "$WORK/probe/stage"
make -sf "$r/controller.mk" STAGE=/home/david/buster-fast-bench/7187-gate-00162-6b38047 controller
cmp controller.sha256 "$r/checks/controller.sha256"
cmp planned.sha256 "$r/lists.sha256"
sha256sum --quiet -c controller.sha256 -c probes.sha256 -c sources.sha256
```

The [new recipe](build/relink.mk) only links. The original, unchanged `pad.o`, `cc.o` and `optimizer.o` from the matched placement feed LLD with the same scripts, static runtime and flags. Compare the input hashes within the build. Debug paths can differ across build directories. Enforce all linked hashes across builds. [Build log](build/rebuild.log) · [Link log](build/link.log) · [Neon's receipt excerpt](build/neon-receipt.txt) · [Neon's input hashes](build/neon-objects.sha256).

Neon's [original makefile](diag/t7s.mk) generated the order before linking. Its relative includes expect `diag/t7s.mk` and `bp/docs/measurements` beside one another under the same scratch root. It runs from the image directory. The independent recipe above runs LLD from `trial/` like the previous t6s replay. The two copies of `src/buster/app/cc.ld` compare equal and both recipes give the same eight hashes. [The small patch](build/order.patch) starts at t6s, [the cumulative patch](build/cand.patch) at the original shared order. Use either one, never both in sequence.

## How the hardware evidence was taken

The recorded stages have ended. Their 53-byte names are for reconstructing the hashes only. For independent reproduction use fresh, separate absolute paths of exactly 53 bytes under `~/buster-fast-bench/`. Regenerate the gate controller with its stage path in place of the recorded path above, starting from the previous verified probe stage. Changing the path changes the list hashes and controller seal. Keep all new evidence apart.

Transfer the files named by `probes.sha256` and `sources.sha256`, both manifests and the named executable images under `bins/ARM/pPAD/buster-cc`, preserving mode bits and relative paths. For the diagnostic stage include `diag/hold`, both diagnostic makefiles below and the frozen, trial, layout and private manifests in `build/`. For the after traces add the candidate images and copy `build/candidate.sha256` as `build/t7s.sha256`. For the decision stage include `controller.sha256` and everything named by it, retaining the name `build/candidate.sha256`. Leave out Git metadata, saved logs and executables unrelated to the measurement.

Each invocation below starts **outside** the lock. The [diagnostic](diag/hold) and [decision](hold) wrappers take the shared 9700X lock per run with a 110-second timeout, pin CPU 2 and record the host, load and busy processes. The [hold logs](diag/holds) and [gate log](holds/block-00.log) include the exit status. The `.outer` files carry the lock wrapper's messages. The entry recipe's range comment was corrected to describe the actual bounds, with the commands unchanged.

```bash
# Diagnostic stage, frozen images first.
make -sf diag/trace00162.mk pad-0
make -sf diag/trace00162.mk pad-3168
make -sf diag/trace00162.mk pad-3696
make -sf diag/entries00162.mk entries
# After the one order change.
make -sf diag/trace00162.mk after-00162
make -sf diag/trace00162.mk after-00129
# From the separate decision stage.
make -sf measure.mk run
```

The [perf recipe](diag/trace00162.mk) uses period one and records the child PID's fault address and IP. Each image gets eight launches over four tmpfs copies. `P` marks events under the launcher name before exec, `E` the compiler name, `D` a redacted high address and `K` a kernel IP. Sequence numbers in the map count only fixed addresses after exec. The ELF map uses containing symbol ranges. Different names at the same address are possible, including memcpy and memmove. [The GDB probes](diag/entries00162.mk) are separate processes with temporary breakpoints at symbol entries. They supply return addresses, never fault counts.

The [uninstrumented command](measure.mk) checks all inputs, copies, binaries and controller before and after the block. Each program gets four new tmpfs copies per case. The unchanged launcher receives `PATH=/usr/bin:/bin`, `LC_ALL=C`, `SOURCE_DATE_EPOCH=1700000000`. It pads the child environment by 40 bytes and uses 12 stack pointers and 332 or 341 string bytes. The child commands are `BIN -O0 -w -c INPUT -o OUTPUT` and `BIN --wf-opt -O2 -w -c INPUT -o OUTPUT`. Read the command status first. On success, the verdict file decides. Only a verified first-block pass admits the second block automatically. A valid loss is final.

Sources adapt the [pinned qualification](pins.sha256) and [00129 diagnostic](../startup-00129-7187-2027-01-01) recipes. Original material uses [Apache-2.0 WITH LLVM-exception](../../../LICENSE). Upstream sources and external inputs retain [their terms](../../../THIRD_PARTY_NOTICES.md). No compiler objects, program images, full perf data or corpus sources are distributed.

---
Agent session: 6b38047c-5b00-83eb-872c-813a08a06056 (Codex thread ID, no share URL exposed)
Model: OpenAI / GPT-6

Agent session: mcp:852d003f-16b6-4a3b-bb5a-292450efab7e (T3 thread ID, private URL withheld)
Model: Google Antigravity / gemini-4-neon (thought_level=xhigh)
