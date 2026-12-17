# Wavefront review follow-up on the Ryzen 7 9700X

[Compiler revision 972214c8](https://github.com/buster14a/buster/tree/972214c823a577a34f2f395fe4cd633c82a9c16e) · [Roadmap](https://github.com/buster14a/buster/issues/5219) · [Review index](https://github.com/buster14a/buster/issues/4961#issuecomment-7806969195)

**Measured** on benchpress are the stock compiler and archiver costs, coverage in disposable observation builds, serialized job durations, and object comparisons. **Modeled** are the worker schedules. This record contains no speedup measurement for a new compiler implementation.

Each build, compilation, timing and test invocation used the shared lock. The launcher checks the inherited descriptor for a write lock, then pins the child to CPU 2. CPU 10 was offline. The stock and counter builds use the CI Clang at the path in [run.sh](run.sh), static production entry point, one layout. Compilation starts a fresh process with resident fixtures, not a cold disk. No machine configuration changes. See [runs](runs.txt), [second pass](focus.txt) and [host, tool versions and counters](extra.txt).

## Time to produce an archive · #5228

Seven measured rounds after round zero. Every round compiles the full batch once to new regular files in tmpfs, then archives the same sorted object names once each with GNU ar 2.47 and llvm-ar 23.1.1 in alternating order. Each archive starts absent. Wall time includes fork, exec and wait for one command, using [elapsed.c](elapsed.c). The two-step columns are medians of the **per-round sums**, excluding lock acquisition and the gap between commands. There is no integrated archive writer here.

| Input | Compile ms | llvm-ar ms | GNU ar ms | Compile + LLVM ms | Compile + GNU ms | Object bytes | Archive bytes |
|---|---:|---:|---:|---:|---:|---:|---:|
| Lua 33 | 9.301 | 4.673 | 7.838 | 13.975 | 17.139 | 677,912 | 686,132 |
| musl 1,336 | 28.257 | 8.950 | 83.858 | 37.258 | 112.043 | 3,524,496 | 3,638,584 |

The same two archivers produced equal SHA-256 digests per workload in the warm-up. These are the Wavefront batches, including the Lua interpreter unit, not the projects' exact installation libraries. Lua's LLVM timings cluster around 4.5 and 5.2 ms by run order. The first archiver sees the outputs directly after compilation, the second after another reader. Rerun a candidate with its own adjacent compile, multiple verified placements, actual library targets, and index/extraction/link checks. A 20% cut in elapsed time against LLVM would require 11.180 ms on Lua and 29.806 ms on musl. A 1.20× throughput ratio would allow 11.646 and 31.048 ms respectively.

| Input | Command | M user cycles | M kernel cycles | Minor faults | Peak KiB |
|---|---|---:|---:|---:|---:|
| Lua | compile | 43.436 | 8.153 | 428 | 19,292 |
| Lua | llvm-ar | 16.784 | 6.844 | 1,286 | 34,732 |
| Lua | ar | 25.038 | 14.522 | 2,156 | 49,088 |
| musl | compile | 116.527 | 37.242 | 651 | 32,640 |
| musl | llvm-ar | 26.089 | 19.301 | 2,262 | 38,228 |
| musl | ar | 265.925 | 195.188 | 21,236 | 62,864 |

Independent column medians. Cycles and minor faults come from [perf stat](extra.txt), whose duration_time was zero and excluded. Peak RSS and all elapsed times come from a separate [wall run](wall.txt). The shell scripts [extra.sh](extra.sh) and [wall.sh](wall.sh) drop the pool statistics flag for timings. No claim about a real server or 8-core throughput follows from these numbers.

## Deferred work · #5226, #5235

[Job table](unity.tsv) · [Replay](schedule.c) · [Complete output for 1, 2, 4 and 8 workers](schedule.txt)

The first probe observes which deferred definitions have a named, undefined symbol after alias and keep roots are processed. After each job it checks all un-emitted definitions again. Parent means the job boundary where that condition first became true, 0 for an initial root. It is an observed first discovery, neither a full call graph nor a necessary semantic dependency. The quadratic observer is only used for discovery. The second probe records five independent RDTSCP intervals per unity job in separate fresh compilations. Every ID matched the first probe's order. Boundaries include lookahead, setup, lazy parameters, structuring, lowering and any encoding triggered in the job. They exclude finding the next job, the final flush, and all parallel costs. No subtraction for timestamp overhead. TSC ticks and hardware cycles differ.

| Unity unit | Jobs | Initially ready | Root tick share | Heaviest chain / summed ticks | Prefix 8 | Early 8 | Oracle 8 |
|---|---:|---:|---:|---:|---:|---:|---:|
| raddbg | 2,324 | 133 | 5.3% | 22.6% | 2.147× | 3.622× | 7.977× |
| radbin | 615 | 68 | 14.5% | 17.8% | 2.622× | 4.986× | 7.939× |
| lnk | 1,644 | 109 | 10.1% | 7.7% | 3.013× | 7.830× | 7.976× |

Replay uses each job's median ticks and indivisible jobs. In the first three columns of [schedule.txt](schedule.txt), the longest ready body by tokens starts first, ties by serial order. Prefix makes children ready after their parent's entire serial prefix completes. Early makes them ready when their parent finishes. Oracle knows exactly the emitted set at launch. The last two columns test prefix release with the earliest serial job first, then a hybrid that gives the first unstarted job priority if ready at an event before picking longest bodies. No queue, replay, memory, merge, or contention costs. Even prefix uses the eventual serial order offline. These are scheduling sensitivities for **only the deferred jobs**, not predictions for a complete parallel build.

| Input | Stored body tokens | Far-store padding | Deferred jobs | Lazy lists | Lazy list tokens | Definition visits |
|---|---:|---:|---:|---:|---:|---:|
| sqlite3 | 728 | 0 | 1 | 1 | 12 | 14 |
| raddbg | 1,716,461 | 738,141 | 2,324 | 129 | 1,408 | 44,076 |
| radbin | 651,107 | 575,140 | 615 | 114 | 1,175 | 28,425 |
| lnk | 798,910 | 663,367 | 1,644 | 192 | 2,040 | 26,360 |
| shell | 203 | 0 | 0 | 0 | 0 | 6 |
| lua33 | 3,288 | 0 | 19 | 19 | 187 | 44 |
| musl1336 | 303,930 | 0 | 912 | 829 | 7,232 | 27,666 |

Padding is actual 64-slot alignment plus the 64-slot kind guard per stored unity body. The offset is shared between kind and data, so each reserved slot spans five logical bytes. Slots include uninitialized gaps, not necessarily five bytes written. Stored lengths count calls to the saving helper. A restored definition can be scanned repeatedly without being stored again. List lengths include parentheses.

## Interner and preprocessor

[First counters](counts.txt) · [Second counters](focus-counts.txt) · [First patch](census.patch) · [Second patch](focus.patch)

| Input | T1M lanes | Initial misses | Repeat hits | Repeat misses | Repeats within 16+8 | Set-only conflicts | T1L misses / requests |
|---|---:|---:|---:|---:|---:|---:|---:|
| sqlite3 | 55,014 | 7,566 | 17,319 | 1,862 | 14,896 | 16 | 781 / 2258 |
| raddbg | 635,414 | 41,434 | 380,352 | 12,348 | 330,539 | 36 | 12454 / 119711 |
| radbin | 68,129 | 17,811 | 23,073 | 4,889 | 22,315 | 11 | 4749 / 11201 |
| lnk | 90,129 | 21,067 | 29,958 | 6,338 | 28,483 | 12 | 5339 / 14112 |
| shell | 13,097 | 2,660 | 4,798 | 640 | 4,392 | 5 | 161 / 405 |
| lua33 | 14,077 | 2,116 | 4,256 | 335 | 3,551 | 0 | 76 / 207 |
| musl1336 | 33,496 | 3,019 | 11,334 | 724 | 11,036 | 0 | 122 / 976 |

Repeated means an exact earlier spelling of equal length in the same 24-lane group. Split requires that earlier lane to be in the same 16- or 8-lane subgroup. Set-only means an earlier home offset matched but no spelling matched. T1L misses count all slow lanes including >56 bytes. These are software table outcomes, not CPU cache events.

| Input | Copies | Exits | Empty exits | Recopied lanes | Equal-length tail lanes | Tag 8 hits | Slow arity 3+4 | Fixed subset |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| sqlite3 | 20,863 | 14,890 | 863 | 594,117 | 66,061 | 1,174 | 1,010 | 55 |
| raddbg | 95,892 | 76,946 | 1,151 | 3,817,111 | 387,865 | 29,260 | 4,910 | 801 |
| radbin | 21,737 | 17,689 | 463 | 727,603 | 170,175 | 2,572 | 2,371 | 361 |
| lnk | 25,864 | 20,615 | 458 | 829,650 | 186,465 | 2,700 | 3,125 | 576 |
| shell | 5,372 | 3,010 | 601 | 128,307 | 10,311 | 195 | 244 | 1 |
| lua33 | 5,892 | 5,062 | 134 | 216,932 | 10,239 | 646 | 676 | 110 |
| musl1336 | 21,966 | 6,788 | 0 | 206,324 | 48,462 | 573 | 391 | 138 |

The old pp_prefix summed tokens preceding the first marker of each raw call, including the entire length when there was no marker. **Use pp_exits instead** for hard exits from successful speculative copies. The counters include entries into the raw expander from the in-tile path. Recopied lanes count intersections with the preceding copied window within an invocation, excluding padding. Equal-length tail lanes count unconsumed suffixes when the handled expansion consumed and emitted equal counts. A slow helper can write past the logical end. Equal length alone cannot establish that the speculative copies survived.

The second pass looks up macro definitions with wf_pp_get_macro, which can materialize lazy entries and record dependencies. The arities and fixed subsets in the table reflect that lookup. A [passive check](passive.txt) reads the arrays directly before materialization, with [the observer changes](check-probe.sh). raddbg has 4,775 known three- or four-parameter stops and 1,404 unresolved lazy stops. Even assigning every lazy stop to those arities gives **6,179**, below the proposed 10,000. The passive fixed-body screen matched 769 known cases, but cannot resolve nested lazy macros. All seven passive runs matched their reference objects, including fixed-time lnk. Use the passive split when estimating eligibility at entry.

The second pass counts every entry to the slow-stop function including recording paths. The arity total includes even function-like names that might not form a call. The conservative bound at entry is the passive known count plus all lazy entries. The subset has at most 32 replacement tokens, excludes variadics, paste, stringification and direct function-macro references by the source checks in focus.patch. Arguments, indirect rescans and dependencies still need checking. Tag8adj tests whether the immediately following input token is the same marked name. It excludes punctuation-separated repeats. The Lua and musl batch template hit counts are lookups, not per-key reuse distributions.

## Expression and lexer screens

| Input | One saved | Ordinary | Simple RHS | Integer RHS within simple | Simple going cold | Fast string / char exits | Offset exceeds 16 bits |
|---|---:|---:|---:|---:|---:|---:|---:|
| sqlite3 | 30,431 | 27,716 | 13,629 | 10,423 | 1,470 | 1708 / 1542 | 1,435 |
| raddbg | 58,275 | 52,468 | 24,838 | 17,256 | 13,948 | 11812 / 2048 | 23,486 |
| radbin | 23,821 | 22,269 | 11,010 | 7,830 | 7,424 | 1739 / 355 | 12,673 |
| lnk | 29,787 | 27,339 | 13,050 | 8,894 | 7,970 | 2203 / 383 | 16,906 |
| shell | 8,337 | 7,556 | 4,275 | 3,620 | 941 | 1687 / 542 | 633 |
| lua33 | 6,388 | 5,859 | 1,786 | 1,109 | 326 | 676 / 314 | 417 |
| musl1336 | 17,909 | 16,253 | 7,632 | 5,072 | 2,146 | 786 / 1274 | 2,092 |

One saved counts reductions with vsp=1 and no lower operator. Ordinary excludes unary and special reductions. Simple pairs match a first ordinary push to an immediate reduction after a fast-bound name or integer, disallowing intervening helper escapes, flushes, extra nesting, postfix operations and short circuit. A matched pair may itself reduce via the cold binary helper. Nothing here measures a dependent stall or branch misprediction. The offset column counts emission steps in which the last start falls outside an unsigned 16-bit window from lexer core entry, including underflow on a source switch. It is a warning against one base per call. Rewinds use the full offset in production.

## Actual preamble work

musl made 985 restores. 466 matched the same entry and generation, of which 159 also passed pre_mac_clean. The ordinary dense memcpy at c_wavefront.c:4858 copied 12,732,920 bytes on same-entry and 23,814,762 on other restores, excluding header-table, field and sparse paths. The sparse macro loop replayed 205,415 of 434,146 IDs on same-entry restores. In the separate byte comparison immediately before that dense copy, 461,230 of 12,091,264 bytes differed across five macro-related tables on same-entry restores. This includes effects of reset and padding. The passive control found 461,190 differing bytes (40 fewer). Neither comparison measures dirty lines or time saved. The longest READY candidate was present 98 times at the capture-chain check and all 98 chained. Lua had 4 same-entry restores out of 20 and 4 of 4 eligible chains.

## Local placement and saved registers

I ran the [placement census](https://github.com/buster14a/buster-performance/blob/c90f1c76d3402779e7dcd5e213b8c92174610ed9/docs/measurements/wavefront-4961-claude-review-2026-12-17/placement/census.patch) from [the #5300 review](https://github.com/buster14a/buster/issues/5300#issuecomment-7807695667) on these inputs. The [additional counters](spare.patch) measure spare capacity **per function** at the shared epilogue for #5300 and #5302. [Raw output](spare.txt) includes the original bit masks as text, the number of functions with an address scan overflow, and comparisons for all 1,374 objects. All matched, using the fixed-time lnk control. This SQLite fixture has 2,602 functions, distinct from the original review's 2,636.

| Input | Scalar locals | In registers | Address marked | Nested or in parentheses | Of those in parentheses | Free at declaration | Capped at function end |
|---|---:|---:|---:|---:|---:|---:|---:|
| sqlite3 | 8,339 | 2,184 | 1,054 | 3,190 | 9 | 890 | 559 |
| shell | 1,946 | 592 | 264 | 717 | 0 | 224 | 116 |
| lua33 | 2,342 | 884 | 359 | 941 | 0 | 454 | 299 |
| musl1336 | 4,325 | 2,102 | 276 | 529 | 41 | 167 | 101 |
| raddbg | 17,521 | 2,046 | 4,673 | 10,122 | 2,993 | 5,558 | 1,456 |
| radbin | 5,571 | 499 | 2,626 | 2,234 | 317 | 1,478 | 291 |
| lnk | 8,092 | 1,258 | 2,179 | 4,010 | 903 | 2,080 | 597 |

The two local paths exclude aggregates. Count an address mark first, then nesting and parentheses. The table omits the remaining outer-scope failures. Free at declaration excludes a full set and a pointer with only the fifth register left. Capped assumes current assignments survive and each new assignment lasts to function end. For each function, limit candidate pointers to the remaining first four slots, add candidate nonpointers, then limit the sum to all remaining slots. This optimistic bound allows reordering candidates. It excludes scope recycling and displacement of a current assignment. Counts do not establish legality, loop frequency or time saved.

| Input | Functions | Saved slots | Unassigned | Flushed functions | Unassigned in buffer | Also usable by capped locals | Odd count of spare slots in buffer, functions | Of those below or at initial frame budget |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| sqlite3 | 2,602 | 11,766 | 3,973 | 7 | 3,972 | 558 | 1,086 | 1,060 |
| shell | 546 | 2,539 | 811 | 4 | 811 | 116 | 213 | 203 |
| lua33 | 1,088 | 5,132 | 2,056 | 1 | 2,056 | 299 | 492 | 473 |
| musl1336 | 2,934 | 12,189 | 5,065 | 0 | 5,065 | 101 | 999 | 926 |
| raddbg | 2,515 | 11,755 | 6,063 | 316 | 5,183 | 1,255 | 1,007 | 752 |
| radbin | 662 | 3,095 | 1,416 | 21 | 1,364 | 280 | 304 | 257 |
| lnk | 1,720 | 8,053 | 3,560 | 32 | 3,508 | 576 | 780 | 630 |

Buffer means the current flush generation still owns the original stack adjustment. An unassigned register here has no local or parameter allocated by the ordinary placement algorithm. Other clobbers still need an audit. Odd counts flag an alignment change if only the pushes and restores disappear. For instance, on raddbg 752 of 1,007 affected buffered functions would bypass today's frame-growth check. The overlap column prevents attributing the same slots to both proposals. Neither proposal has been applied to the generated code.

After the reference runs below, use a checkout of buster-performance containing the pinned commit for the upstream patch. [spare.sh](spare.sh) verifies its digest and normalizes its path headers before applying either patch.

```bash
git -C "$PERFORMANCE" show c90f1c76d3402779e7dcd5e213b8c92174610ed9:docs/measurements/wavefront-4961-claude-review-2026-12-17/placement/census.patch >original-placement.patch
bash spare.sh >spare.txt 2>&1
```

## Object checks and reproductions

[Checks and readelf counts](checked.txt) · [Fixtures and commands](check.sh) · [Time repeat](time-check.txt)

Of 1,374 objects the first control vs probe differed in one byte in lnk, at one-based offset 1,929,058, in 13:12:06 versus 13:12:07. The two static drivers relinked with [fixed.c](fixed.c) wrapping time() gave identical lnk objects. The second probe used that wrapper for every input, compared against the first stock objects except for lnk, which used fixed stock. All compared equal. This checks probe transparency on these inputs. It does not certify conformance.

The five relocation counts use the symbol **index** to select STB_LOCAL STT_FUNC defined in .text and a PC32 or PLT32 entry in .rela.text. At-or-before compares the final symbol value to the relocation offset. It approximates what the encoder could already know. All selected addends were −4. An early analysis used an awk hex conversion that returned zero. The published script uses explicit digit conversion and requires positive local call counts. The skipped-group and driver tests give statuses, symbols and diagnostics for the static driver and CI clang.

## Reproduce

On benchpress point BUSTER at a checkout with the pinned commit. Use a fresh private directory and copy this record into it. Provide a personal EXCLUSIVE_OWNER. The workload and fixture roots match the [previous record](https://github.com/buster14a/buster-performance/tree/734f656886480f55a5a37825a7791340b9acb38e/docs/measurements/wavefront-5219-coverage-2026-12-17). The resident inputs were reused. No installed system headers or host settings were changed.

```bash
set -euo pipefail
export EXCLUSIVE_OWNER="${EXCLUSIVE_OWNER:?choose a lock owner}"
sha256sum -c SHA256SUMS
mkdir stock
git -C "$BUSTER" archive 972214c823a577a34f2f395fe4cd633c82a9c16e \
    'src/buster/compiler/c_wavefront*' src/buster/compiler/host_isa.h \
    tools/wavefront/wf_cc.c tools/wavefront/wf_cc_start.c \
    tools/wavefront/wf_driver.c tools/wavefront/wf_bench.c | tar -xf - -C stock
cp -R stock probe
(cd probe && git apply -p2 ../census.patch)
bash run.sh >runs.txt 2>&1
bash extra.sh >extra.txt 2>&1
bash wall.sh >wall.txt 2>&1
bash focus.sh >focus.txt 2>&1
bash check-probe.sh >check-passive.txt 2>&1
bash check.sh >checked.txt 2>&1
source <(sed '/^for variant in stock probe/,$d' run.sh)
run_locked "$clang" -Wall -Wextra -Werror -O2 schedule.c -o schedule
run_locked ./schedule <unity.tsv
```

The checked-in TSV joins each unity probe job (walk 1) to five tick files by workload and serial position, checking each one-based definition ID. To rebuild it, take fields 3–6 of each job line and append field 3 from each matching tick line, prefixing the workload. Other inputs' job lines are in [other-jobs.txt](other-jobs.txt). The reported schedule uses the published ticks. Timings and object timestamps can vary. The od offset in extra.sh is for this exact fixture. The logged compiler path uses $HOME. No benchmark binaries or corpus files are included.

The observation patches include context from the linked revision of buster, copyright 2026 David Gonzalez Martin, under Apache-2.0 WITH LLVM-exception. The added C sources use those terms.

---
Agent session: 6b239f91-e05c-83eb-a919-9f7dbc32005b (OpenAI Codex session ID, no share URL is exposed)
Model: OpenAI / GPT-6
