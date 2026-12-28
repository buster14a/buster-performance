# Jump facts after the statement-expression correction

These are the checks for buster #6688 before timing the updated source.
The first review and the old sweep concerned a different revision.

| Name in the tables | Buster commit |
| --- | --- |
| newmain | 0800396d67240272638ae0c0e5b7d95c96e309ba |
| shared | 214e4f725e7b9532b7b05caefb4d1026b072fa18 |
| dups, superseded | 2702e2b9a6bc69fe68cee5521e3070c0fcb6c6a0 |
| neworacle | newmain with only the length shortcut disabled |

The shared tree is 77b60d2ad0a4ebdde958faeaea4124be5e0c0c55.
Cloud is an EPYC 9V74, minipc a Ryzen 9 7940HS. Both used the vector host
flags, Clang 23.1.4 and drivers.flags, with `--wf-opt -O2` for opt.
Object comparisons are within one driver and host unless otherwise noted.

## Limits on work

For the indexed passes let T count body tokens, L label definitions, D
declaration queries, G jump queries and C active cleanups. The lazy
origin walk reads at most ceil(T / 64) windows. Its set bits identify
the candidates. A sparse slot maps an interned identifier to a packed
row. The index must fall within the current prefix and the row's ID must
match. Resetting the prefix costs one store. For every direct target
the minimum and maximum origin suffice to decide containment in a
contiguous interval. Their combination over any subrange has the same
property. Label placement updates the maximum relevant direct origin
even if a previous query has already run the scan.

When necessary the grammar walk gives ordered label positions. The
range tree combines L leaves and L−1 internal nodes. The malformed
duplicate case uses two linear passes over the labels once. Searching
for the endpoints then visits at most two nodes per level to combine
the range. The reverse scope walk caches group and statement ends,
including the next case outside nested switches. A jump out searches
a prefix of the open cleanups. Release links pass over adjacent VLAs.
B1 computes its more conservative repetition bitmap once per capture.
A previously marked local binding skips the already visited prefix.
A statement expression can expose the initializing binding again.

This gives O(T + L + (D + G) log(L + C + 2)) for those passes plus
the cleanup calls emitted, counting each active expression level queried
by a computed jump. Nesting is bounded by the compiler. Testing a
crossing takes constant time after the relevant facts are built. Only
a possible crossing triggers a search inside the actual list, in
64-token windows through its first identifier or closing brace. For
siblings the lists are disjoint. Nested lists can cover the same tokens
at each active level. The bound concerns jump work and excludes other
parsing, recovery recompiles, optimization and execution time.

Use [the generators and baseline patch](../../) and [the observation
build](../../indexed/). On minipc the 70 newmain rows reproduced
[the original parent table](../../parent.tsv) exactly, including all
eight counters, object hashes and frame sizes. The other 74 parent
objects matched the proposed objects. Of the 70, only five long
cutoff cases changed. The 144 instrumented objects matched the
production ones on each host. They linked and ran.

The four `work/shared-*.tsv` tables have driver, input, bytes,
SHA-256, frame, static copies, windows, candidate tokens, name accesses,
grammar tokens, scope tokens, steps, list queries and copies decided.
Steps now include list windows. A label inside a statement expression
can request the one origin pass even if no list follows.
[The extension](work/counts.tsv) reaches 16,384 exits to one target.
[The stack test](work/limits.tsv) reuses [limit.c](../limits/limit.c)
and shape.c. The labeled long case at 128 arrays went from 128 copies
and SIGSEGV on 1 MiB to zero and exit 0. The 1,024-array case shows
the same transition at 8 MiB.

## The review blocker

[frames.tsv](work/frames.tsv) compares [the two expression inputs](../lifetimes/)
and the two paired-list controls [con.c](work/con.c) and [lit.c](work/lit.c).
Use `-std=gnu17 -w -c`, link with gcc and run with 1024 and 2048 KiB
using the same stack limit. Inspect f with `objdump -dr --disassemble=f`.
The copy column counts rep movsb and memcpy relocations. Small copies
can also be inlined.

* In expr the 145 arrays expire on leaving the expression. A jump from
  outside it cannot preserve them. At 1 MiB, dups faults in both drivers.
  The parent succeeds in cc and faults in opt. The corrected builds have
  zero copies and both succeed. At 2 MiB all builds succeed.
* In tail the final operand can still jump back while the array is alive.
  The newmain cc executable returns 1. Both corrected executables return
  zero, as do Clang and GCC at O0 and O2. The self gate checks this
  alongside a space bound on a one-array version and computed re-entry.
* The first initializer in each paired control is constant. The following
  name belongs to a different object. In cc the frame falls from 0x4058
  to 0x3048 and the two copies become one. Opt retains one copy.
  [listwin.c](work/listwin.c) moves the first closing brace and the second
  list's first identifier with arguments 0..127 and 0 or 1 for the kind
  of jump. All [512 compilations](work/series.tsv) made two queries and
  chose just the second copy. The instrumented objects matched and every
  program read the old value correctly. Both hosts agree.

## Redundant structure walks and memory

Build [structgen.c](work/structgen.c) with Clang C17. For powers of two
from 16 to 512 and modes 0..3, compile its output with opt, GNU17,
`-w --opt-verify --opt-report`. In a separate build log the tile count,
`body != NULL` and `eng->b1_refused != NULL` at entry to
`wf_structure_core`. Count captures and additional walks inside B1
over 80 tokens. Compare objects and all non-probe diagnostics to the
plain build, then link and run on 256 KiB. Cloud's
[before](work/scan-before.tsv) uses 9123f2364f35 and minipc's uses
a4a25f7c86b3, just before removing the redundant calls on the
updated base. Their tables agree byte for byte. So do the two
[after tables](work/scan-after.tsv). The four modes test plain,
aligned, aligned with generic selection, and the last with fallback.
512 generic lists formerly paid for 513 extra 12,830-token walks.
Now all 24 cases have zero extra walks, the same capture counts,
objects and fallback reports. A new B1 attempt still has to size its
tables. The jump facts persist across the retry.

[peak.c](../../peak.c) uses wait4 with three alternating observations
per arm on Cloud. Comparing 071dd5978dc4 to 9123f2364f35 isolates
the [row packing change](memory/dense-medians.tsv). Minor faults fell
in all 16 pairs. Removing just the row ID check loses L0 in unit 3
of the jump work test (alias.txt). Removing just the prefix check
adds 128 spurious copies in unit 9 (previous.txt). Both checks together
pass. Against the updated parent the largest [median RSS increase](memory/medians.tsv)
is 212 KiB on opt raddbg. These are footprint observations only.

## Diagnostics, output and integration

* [The Cloud gate](gate-shared.log) passed all 14 gates outside san.
  The pinned Clang headers were visible as /usr/lib/clang/23 during
  the run. The separate integration fixture needed the same header
  mount after initially failing to find stdbool.h and stddef.h.
  Minipc passed [san](minipc/gate-san-shared.log) and
  [msan, tsan and equiv](minipc/gate-extra-shared.log) on this tree,
  including the QEMU startup checks absent on Cloud. ASan and UBSan
  also ran the 889 inputs in each driver at tile 31. The minipc v3
  build passed self, the 144 objects and default-tile comparison.
* [The matching receipts](shared-receipt.txt) cover 144 counted builds,
  40 result logs, a batch containing 260 functions in both orders
  and at tile 16, opt verification, its reference output and the
  fixed-header RAD object. The eight logs in diagnostics/ are for
  the default tile. Each matches 16, 31, 64 and 257. The test compares
  exit status and the entire diagnostic stream within each pair, then
  compares accepted objects byte for byte. Per host 3,840 refusals and
  5,050 accepted results match. Some refusals produce several lines.
  Twelve of the inputs were independent DeepSeek Flash tests. The
  [previous note on GCC 16](../../minipc/) still applies. Minipc
  omits that reference's O2 run for the value comparison and keeps
  every Wavefront case.
* [The inventory difference](inventory.diff) gives the two objects
  that changed out of 3,686. The control builds the parent with
  `bool back = false;` in wf_list_again_cold and leaves its full
  search intact. All 3,686 then match. Both drivers remove 42 static
  copies in rd_frame and rd_window_frame together. The native RAD
  builds use the hosts' own headers. The fixed-header builds use the
  [same header snapshot](../final/) for a cross-host comparison.
* [The review rerun](review/) uses the [same inputs](../review/) with
  the two trace4 observer patches. The generation number here is an
  observation counter incremented at a fresh prefix, unrelated to slot
  validity. All 640 VLA choices and full reports matched. The test
  runs three pairs of executables at 64 alignments under 256 KiB.
  The reset and retry traces and the 192-row [draft matrix](review/room4-matrix.tsv)
  using [room.c](../retry/room.c) show distinct reads, one origins walk
  and fresh placement. Both machines agree on the listed traces,
  outputs, reports and manifests.
* The combined pair added #6665 at 69fcd376edc2, #6681 at
  af478767083e and #6687 at 32c8b30a717b to newmain and shared.
  I kept main's removed sema exceptions removed, the new redeclaration
  rows, the updated B1 tests and one definition of the null constant
  helper. Both module insertions, the jump assignments and both engine
  fields survive. The resulting trees were 3bdc1777adc1640544a8b003217a458a53cd67d8
  and a717dcd76c685837f619f9bf6bbe96545db6db52. They passed
  the paired execution tests. The latter also passed self and the
  [combined errors fixture](review/mix4-errors.log).
* A separate pair applies just #6697's address-taking commit
  f1c4238c375d on both sides. Insert the keyword comparison into
  the full and tail masks of the shared scan so both specializations
  see it. For each of 0..63 semicolons after the opening brace of every
  pa_word_* function, compile its pointee_addr.c in both drivers.
  The [128 objects and reports](review/out.tsv) matched within pairs
  and every run with the same Clang-built caller matched Clang output.
  These experiments leave the adjacent PRs out of #6688.
* The standalone module checker finds the same two pp-to-lex uses in
  newmain and shared. I reported the [independent issue](https://github.com/buster14a/buster/issues/6269#issuecomment-8159440740)
  to the owner. The two proposed logs use the temporary table
  described there. They both have zero findings. No exception was
  added to the PR.

## Additional executed inputs

I also ran [the GCC execute slice](../gcc/) on Cloud with the same
verified GCC 13.2.0 pin and the harness at 0800396d6724.
Follow the same procedure with newmain and shared in place of main
and dups, with the Clang 23 resource directory mounted as for the
Cloud gate. In particular these numbers use this run's header
environment. The comparison is between arms of this run.

The [verifier](gcc4-verify.log) accepted 10,080 rows for 1,680 programs
and six compilers. Both driver pairs matched exactly on their 1,680
rows after changing only field 3 and the arm directory immediately
before original.o in field 11. That includes all failure reasons.
There are still 13 failures for cc and 20 for opt in both arms of
[the original suite](gcc4-summary.md). Run `xz -dc gcc4.tsv.xz | sha256sum`
for the raw table. Its hash is
`3512ca26b7a1c6556dd04bd92f913fb3508c8425b58f3846c4505af136ba78b7`.
