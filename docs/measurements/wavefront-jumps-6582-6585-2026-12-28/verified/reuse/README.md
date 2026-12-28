# Which reader goes first

With the expression fix, both hosts agreed on the four counter tables,
35 comparisons of complete logs, the batch, the strict optimized
object and the Clang reference output. The 42 SHA-256 values are in
guard-receipt.txt. This was checkpoint 680ef47824aaf7ac3cd1729ce5760b3fea83e07f.
The first three tables in that order are the precise-*.tsv files in
the parent directory. The fourth is ../expressions/guarded-after.tsv.
The Cloud inventory still matched ../corpus.txt. Minipc also built the
x86-64-v3 drivers. All 144 objects, the optimized fixture and the default
tile comparisons on that build agreed. See guardv3-receipt.txt, where
the stress tables omit the eight counters. The four programs in
expansions/ mix same-name labels, a VLA, repeated initialization and an
always_inline body. Both Cloud readers kept their parent's objects on
each program. All eight linked and ran.

The module checker caught a read of WfOptCtx.emitting_fallback from
lower. Marking only B1's spans as immutable removed that dependency,
but lost reuse on four sources. Compare b1-first.tsv, the four rows
from minipc at 7f943b7051430001d7e1269ded825f36c9781624, with
../precise-extended.tsv, using the same generators and commands.
An ordinary check of a stored function can precede a second read.
Both readers now explicitly identify a stored span. On the rebuilt
minipc drivers at 443a7ad4bf883331f9c612eca8ef458e40fb7415 the four
tables again match guard-receipt.txt under the new file names. In
particular, nested-128 takes 39 origin windows, 1 candidate, 2,450
grammar tokens and 2,449 scope tokens, half the corresponding values
with that dependency fix alone. The generated objects did not change.
The module comparison against 100934651 passed without new exceptions.

## Memory

peak.tsv is from the Cloud vector binaries at the first checkpoint above,
against 100934651. The C program checks the corpus descriptors and takes
three samples per arm for each driver and input, in ABBAAB order. Fields
come from wait4 on each fresh driver. peak-medians.tsv gives the medians
and their differences in KiB and faults. The largest median increase was
484 KiB on optimized raddbg. This measures resident pages, including
pages touched in the new lazy tables. It does not measure throughput or
virtual address space. Use the same pinned inputs and RAD flags as for
the object checks.

```sh
clang -O2 -Wall -Wextra -Werror -I. "$M/peak.c" -o build/peak
build/peak "$INPUTS" "$SCRATCH" "$BASE" "$HEAD" $(pkg-config --cflags freetype2) \
    -isystem "$(clang -print-resource-dir)/include" \
    -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include > peak.tsv
```

## Gate run

gate.txt records the default Cloud run at the first checkpoint and
the isolated retry of its sanitized B2 execution test. The gate passed
through opt before hitting the per-process limit of 120 seconds.
The exact same binary completed on its own under a 300-second timeout,
taking 133 seconds with ASAN_OPTIONS=detect_leaks=1:halt_on_error=1
and UBSAN_OPTIONS=print_stacktrace=1:halt_on_error=1. All 27,593
functions matched the IR. This retry does not count as passing the
standard gate. The new build runs that gate separately on minipc.
