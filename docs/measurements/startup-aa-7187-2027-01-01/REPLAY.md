# Replay the A/A calibration

## Check the observations offline

Use the [original screen at b2e04f465d](https://github.com/buster14a/buster-performance/tree/b2e04f465d33b6d54f0a5d16ec6d5d72a72e53c3/docs/measurements/startup-00162-7187-2027-01-01) beside this directory. The two directories alone suffice. From this record, with a C17 compiler and libm, Bash, GNU Make, GNU coreutils, findutils, awk, grep, sed, patch and xz, run

```sh
make -s replay
```

This checks [the inventory](SHA256SUMS), [the pinned files](pins.sha256) and the [freeze](freeze). It regenerates the role manifests and all 11 lists from the pinned selection. It checks the hashes of the images, tools and source inventory recorded in the stage, the two [placement reports](checks), 56 distinct source inodes, 130 ordered lock receipts, 590 losslessly compressed raw streams, and all tables. No benchmark or compiler under test runs. A successful replay reproduces the observed losses. All temporary writes, including the 21 corruption tests, use a scratch directory.

* [records/A000](records/A000) through A099 contain the five original `00-s*.log` streams per screen. Each still says `# block 0` because the unchanged recorder only ran its first panel. [records/P000](records/P000) through P029 contain one stream per direct pad. A `# slot` line gives cycle, row, slot in the order, role name and copy number. Child columns are one-based list index, minor faults, major faults and output bytes. The lines below each list identify executable, inode, stack shape, digest, completion and summed usage. Only the child's minor faults enter a median.
* [The ledger](COMPLETE) binds [the 130 hold hashes](records/holds.sha256). Each [hold](holds) includes its own uncompressed stream hashes. [The outer streams](queue/streams.sha256) were empty except for [one settling message](queue/A000.outer). For a spot check from the record root, compare `xz -dc records/A000/00-s0-0.log.xz | sha256sum` with the corresponding line in [A000.log](holds/A000.log).
* [The reader patch](reader.patch) applies **offline only** to the pinned `decide.c`. It changes the image identity assertion to require equality, extends the inode check across blocks and reads the one-slot position records. [Analysis](analyze.c) reuses the original rotation table, copy checks, median, five vetoes, strict guard and boundary tests. [Independent numeric sorts](audit.mk) select by list index and match both middle values of every median. The reader also checks every filler child. Damage tests operate on the uncompressed streams after seal verification and require invalid-data exit 2.
* The 100 fixed-role outcomes in [blocks.tsv](tables/blocks.tsv) are the trials. [cells.tsv](tables/cells.tsv) gives all slots, signed differences, case votes, guard misses and full decisions. [rates.tsv](tables/rates.tsv) uses Wilson limits with center `(x + z²/2)/(n + z²)` and half-width `z sqrt(x(1 − x/n) + z²/4)/(n + z²)`. [pairs.tsv](tables/pairs.tsv) has the separate diagnostic. For n non-tied blocks and k the less frequent sign, double the Binomial(n, 0.5) lower tail through k, capped at one.

## Reconstruct the measured inputs

Start with the exact [Buster source](https://github.com/buster14a/buster/tree/f52284f6477a5f5e152c898d10e7bf29f80410f1). Follow the sibling [rebuild instructions](../startup-00162-7187-2027-01-01/REPLAY.md#rebuild-the-binaries), including [the private sysroot](../directive-helpers-7187-2027-01-01/build/packages.sha256). Stop at the verified t7s images and probes. No original qualification command is needed. The relink used LLVM 23.1.4, the original 24 objects and the archived t7s order. [Before](build/before.sha256) and [after](build/after.sha256) agree. Debug paths can change object hashes in a new directory. All eight final executable hashes must match [the link receipt](build/link.sha256). Only t7s images were transferred for measurement.

Neon built the t7s images on the minipc and I independently rebuilt the probes, capture and inputs on Debian 13. Both sets of probes matched the pin. For the latter, run the sibling [prepare recipe](../directive-helpers-7187-2027-01-01/prepare.mk) targets `prepare inputs` from an empty probe directory with `BUSTER` set to the absolute checkout path and upstream Clang 23.1.4 first on PATH. The inputs come from c-testsuite `5c7275656d751de0e68b2d340a95b5681858ed07` and the tiny source. Use Debian 13 **GCC 14.2.0-19** and glibc 2.41 for the separate position controller. [Tool hashes](build/toolchain.txt).

With `record` the absolute directory containing this file, `images` the verified image directory and `probe` the probe directory, the stage was constructed as follows. Keep the recorded stage path for offline hash reproduction only.

```bash
set -euo pipefail
export LC_ALL=C SOURCE_DATE_EPOCH=1700000000
unset CPATH C_INCLUDE_PATH CPLUS_INCLUDE_PATH
pin=$(realpath "$record/../startup-00162-7187-2027-01-01")
cd "$probe/stage"
clang -std=c17 -O2 -Wall -Wextra -Werror "$pin/capture.c" -o tools/capture
cp "$record/../shared-lexer-7187-2027-01-01/tools/places" tools/places-script
mkdir bins
(cd "$images" && tar -cf - t7s/p*/buster-cc) | tar -xf - -C bins
make -sf "$record/prepare.mk" setup
for path in "$record"/freeze/*.sha256; do cmp "$path" "${path##*/}"; done
```

[prepare.mk](prepare.mk) creates one independent directory per role. At transfer, I sent the files named by the manifests, the lists, directory links, recipes and only `bins/t7s`. I made the other six directories on Benchpress with the same `cp -R --reflink=never` loop. The [56 on-disk origins](checks/origins.tsv) were checked for distinct inodes at A000. All image hashes were checked before and after each block. Within each block the recorder makes and hashes **new** single-link copies in tmpfs, all live concurrently until collection ends. All 14,360 observed copy inodes were distinct across the two series.

## Acquisition details

The recorded stage was `/home/david/buster-fast-bench/7187-aa-7187-6b380ca881`. The [run](measure.mk) was started with `make -sf measure.mk run` once from this fresh 53-byte directory on Benchpress. The hold wrapper is [the original](../startup-00162-7187-2027-01-01/hold) with the session owner and title changed. Each hold uses `exclusive.sh`, a 110-second timeout and CPU 2 alone. The recording period was 20:41:28–20:45:16 UTC on 1 January 2027. The loop archives a complete block before acquiring the next lock. It never consults a measurement to decide whether to continue. An independent experiment would need a new empty path of the same length and the corresponding regenerated list and controller hashes.

The pinned [capture](../startup-00162-7187-2027-01-01/capture.c) runs the pinned `fault-child` with only `PATH=/usr/bin:/bin`, `LC_ALL=C` and `SOURCE_DATE_EPOCH=1700000000`. Preserve the 40 padding bytes and two or one extra pointers. Child commands are `BIN -O0 -w -c INPUT -o OUTPUT` and `BIN --wf-opt -O2 -w -c INPUT -o OUTPUT`. The launcher verifies 12 pointers and 332 or 341 string bytes on the first input, starts a new process per input, checks `wait4` status and a fresh nonempty output, then deletes that output. File size makes no equivalence claim.

[position.c](position.c) uses that same copy routine, launcher and padding with one role, called t4p in the raw log because it occupies slot zero. It too is t7s. All three lists within a matched round use the same physical executable. L is the original sorted list, S its target alone. F swaps the first and target inputs. The pinned launcher requires ascending absolute paths and unique basenames. Only F's fillers use directory aliases `slot0000001` and `slot0000002`, each a link to `single-exec` with the same name length. The two runs of fillers stay internally sorted. Setup reverses the alias substitutions and compares the sorted members to L. Every target path is identical. Every input path is 108 bytes. [Lists](lists) · [Digests](freeze/lists.sha256).

The [plan](PLAN.md) assigns each of the six S/F/L orders 140 rounds per pad across the 30 blocks. Within one block 28 rounds cannot divide evenly into six orders. The [strata](tables/strata.tsv) group the five blocks with the same first order. The [distributions](tables/distributions.tsv) use zero-based indices for role (plan order), launch slot (0–6), copy (0–3) and list (0 S, 1 F, 2 L).

All new records and adaptations use [Apache-2.0 WITH LLVM-exception](../../../LICENSE). The external inputs retain [their terms](../../../THIRD_PARTY_NOTICES.md). No binaries, object files or corpus sources are distributed.

---
Agent session: 6b380ca8-81d0-83ed-b9a0-2cf2d7f2306b (Codex thread ID, no private share URL exposed)
Model: OpenAI / gpt-6.3-astra

Agent session: mcp:740564d0-da13-4ede-8b6e-9519ab64bbf9 (T3 thread ID, private URL withheld)
Model: Google Antigravity / gemini-4-neon (thought_level=xhigh)
