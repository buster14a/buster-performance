# Comparing the prototype trees

[The estimate](work/experiments.tsv) includes both the file-scope stage and the complete test driver. Each pair of rows belongs to one source tree. Read across to compare controls and use the parent column for comparisons between experiments. The table covers successful counting runs. [All source variants](experiments/arms.tsv) include dedicated counters, rejected experiments and deliberate faults. Only the selected production implementation belongs in a compiler build.

## Where to start

The [earlier Ryzen census](../wavefront-6506-filescope-census-2026-12-26/README.md) measured just 8.9%, 29.2% and 26.4% of the respective file-scope buckets for unreferenced header declarations. Even including every unused static definition left raddbg at 13.6%. Live initializers were 51.7% there. This ruled out simply waiting longer to process the same declarations as a complete solution.

The first prototypes varied two independent decisions on the [compiler parent](https://github.com/buster14a/buster/tree/1c0dde194b39256dc6b379df161d38f92b5c9aca). One changed the unit of data emission. The other changed the lifetime of declaration tokens. Each had to survive full-driver accounting. All instruction counts below are offline estimates.

| Starting point or prototype | File-scope instructions on raddbg | Driver instructions on raddbg | What it tested |
| --- | ---: | ---: | --- |
| `parent` | 71,463,868 | 510,472,173 | Before this series |
| `matrix` | 67,658,805 | 506,667,266 | Derive the flat layout first |
| `nest2` | 62,289,789 | 501,320,145 | Learn a layout from the general aggregate reader |
| `hybrid` | 58,081,222 | 497,111,909 | Combine the two sources of typed columns |
| `blocks64` | 53,418,048 | 492,454,957 | Bound the work to 64 rows and replay typed leaves |
| `shared` | 71,576,700 | 510,613,932 | First attempt at sharing prototype and body storage |
| `slice64` | 71,117,704 | 510,095,447 | Share short lists and bodies without changing large ones |

The experiments are cumulative only along the edges recorded in [the source graph](experiments/arms.tsv). Some rows change several related details. For instance `atomparent` has the first combined emitter, shared storage, the wide conversion fix and the deferred `_Atomic` fix. Adding the first six deltas would double count work.

## Tables

* **Layout and values.** One column describes a source position, token kind, destination bit and width. A cheap flat description and the usual C initializer walk both feed the emitter. The latter already knows the active union member, nested designator, strides and omitted subobjects. `layout3` tried a second grammar. `dict` and `rank9` tested keeping multiple shapes when layouts recur. The bounded path records and checks the structure, folds uniform columns and replays required union notes for each row.
* **Typed exceptions.** A shape match cannot settle an integer conversion. A negative enum combined with an unsigned operand can produce an unsigned 32-bit value before a wider store. `bitwise2` restores the typed conversion. Adjacent strings, relocations and varying field expressions use a separate mixed layout. `strings3`, `templ2` and `cols3` progressively share that work. Removing the remaining irregular-row reader in `strip3` added 3.08 million file-scope instructions to raddbg. Only validated groups commit bytes. Names, addends, strings and relocations retain input order.
* **Repeated expressions.** `offsets` through `offclean` derive an offset column from the member layout after one checked example. `ev8` through `enames` group fresh, consecutive enumerators, leaving expression and representation transitions to the normal enum reader. `sum16` handles long runs of additions. `terms16` tried sharing the flat scalar array path and cost extra on musl. `termd` and `termp` instead form groups of repeated expressions with common operations and operand types. `series` shares those columns with the enum reductions. The evaluation uses C integer promotions and the original operator grouping.
* **Packing.** A vertical vector can be mostly empty in a short group. `parts`, `shuffle` and `shuffleone` test packing several fields of the same row into one vector. `flatstrip` exposed a regression when wide rows lost their original decoder. `whoriz` and `wbatch` tried specialized handling. `quad`, `bands` and `window` explored stores crossing word and vector boundaries. The selected reader also accepts two 64-token windows for longer rows. `mask2d` through `endcap` handle matrix subrows, holes and final braces. `period` compares a token stream with itself one row earlier. The four-entry layout history and short-span matching in `spanall` and `fulltable` avoid rediscovering the same row. The former separate flat structure and matrix decoders were removed.
* **Fallback.** A long row, unresolved expression or designator may end a group. The compiler resumes from the first unconsumed row. The generated wide-row and matrix measurements include deliberately irregular input. Partial rows with alternating shapes and exceptions near the start can still cost more than the old reader.

## Declarations

* **Live tokens.** `packet` and `dense16` explored more compact backing stores. `slice64` avoided a second list while retaining the existing body format beyond the short window. Both readers keep the data distinguishing `_Atomic` from `auto`. A prototype lookup and body replay can occur in either order. The owner's list survives a lookup.
* **What to defer.** `borrow` moved the parameter parse. On raddbg it reduced the file-scope count from 53,548,988 to 51,800,660 and **increased** the driver count from 492,804,444 to 494,960,333. Restoring scopes at use dominated. `frozen` and `frozencols` missed definition-time incomplete types. `heldgen`, `heldvec`, `queuevec` and `sigs1counts` separated reading checked type words from building a signature. The definition fixes the meaning of each typedef. A subsequent call can use the words directly, even from a scope where a local hides that name.
* **Pragmas.** `pfused` moved part of the scan to the structural pass. Its file-scope count matched `pmerged` on raddbg and its driver count was 610,766 higher. `pmerged` uses an output marker, checks retained tokens on a rolling tile and visits pragma bits in source order. The pipe consumer stays conservative. A split `_Pragma` must travel with its operands through the producing side of the pipe.
* **Parameter and record batches.** `fpcols` through `fpjoint` tested runs of function pointer typedefs and a common parameter reader. The shared reader validates positions, qualifier and rank codes, pointer forms and the scope of earlier parameter names. `recordspan` and `recordcompact` copied or compressed the bodies differently. `recordscan` through `rgorder` reuse the validation of a record range and recognize fresh tag/typedef pairs. Required tags and names are bound immediately. A body can remain unparsed under the same eligibility rules as the existing record store.
* **Prototype batches.** `freshq` tried delaying signatures without an existing prototype. It added driver work on raddbg. `prblock` through `prtest` instead consume adjacent prototypes using existing parenthesis and file-scope boundary masks. The arrays for names, type results, storage and parameter spans share the same order. Only new names are eligible. `prstamp` failed the dirty-log boundary control. `prslots` handles the transition past 4,096 dirty entries without truncating the count. The parity fixture clears old log entries between readings so stale entries cannot make an incomplete reset look correct.
* **Diagnostics.** `scope1` and `scope2` move completeness checking to the point of definition. `returns` checks the result before saving a prototype. `inlineguard`, `inlvec`, `inlreuse` and `inlcert` refine early checking of unused inline definitions. Only exact previously checked lists within a fresh inline run qualify for reuse. The hash selects a candidate. Both token kinds and spelling data must match. Deleting either check independently admits an invalid declaration in [the mutation test](checks/traces.sh). `once`, `cached`, `inldup` and `inltrim` tried to retain more materialized state. Their total costs outweighed the saved reads.
* **Definition runs.** `qphrase` tried the prefix memo. `qgroup` and `qshort` split a whole definition header into a result column plus parameter columns. `qfront` moves the group behind the declaration-state reset. `qroom` and `qplain` stop checking prototype capacity at every failed phrase or unrelated declaration. `qsig` routes every signature to the full store. `qgp` retains the compact plain signature convention. `qtight` needed a store unavailable in the v3 vector layer. `qclean` uses an alignment shuffle and masked stores. `qfinal` encodes arity, register-width mask and signature choice without changing the layout of a prototype. The ordinary reader handles adjustments, type rows, attributes and exceptional syntax.
* **Comparison.** `qverify` and `qcheck` change the test driver alone. Postponing a signature can change its slot number. Compare its binding, arity, variadic bit and all parameter words, including the plain signature store. The `qmutant` control changes a pointer parameter to an integer while preserving the original arity, mask and binding. The test detects the first incorrect word.

The grouped declaration readers leave file-scope order intact. Each can stop without consuming the next declaration. The change adds no user switch and no parallel scalar implementation.

## Repeating matrices

The [25-seed sweep](work/periods.tsv) isolates four losses in `qcheck` at 512 rows. The [first experiment](experiments/cyclea.patch) concatenates the already validated columns of two adjacent rows. It handles alternating omissions well. [A second experiment](experiments/cycleb.patch) checks the syntax of a repeating subarray, verifies each member name and evaluates columns of compound expressions. It fixes two different losses and is worse on seed 10. [Combining them](experiments/cyclec.patch) finds the period from the closing braces before reading fields. It still pays to look up earlier single-row shapes on seed 48. [Discarding those shapes after a match](experiments/cycled.patch) improves all 25 seeds against the original parent.

| Seed | Parent | Candidate | Pair | Expressions | Period | Drop stale shapes |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 10 | 882,431 | 458,451 | 455,378 | 1,147,624 | 512,748 | 512,233 |
| 32 | 127,836 | 202,619 | 24,784 | 202,614 | 116,198 | 74,294 |
| 48 | 94,228 | 189,703 | 24,436 | 189,698 | 109,558 | 31,956 |
| 80 | 3,621,326 | 3,893,370 | 3,891,322 | 164,896 | 166,071 | 166,117 |
| 96 | 1,644,062 | 2,160,250 | 2,158,202 | 118,210 | 62,116 | 62,169 |
| 112 | 111,084 | 109,101 | 109,296 | 109,096 | 109,723 | 109,725 |

Each cell counts estimated file-scope instructions. On raddbg the last version cost 34,046 more than the candidate. A good result on the four outliers is insufficient evidence to include a second matrix reader. These are development snapshots, including attempts that rely on the low byte of a token count when bounding a mask. They have no release gate or hardware qualification.
