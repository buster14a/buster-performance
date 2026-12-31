# Instructions per token and storage across tiles

The [issue](https://github.com/buster14a/buster/issues/6546) asks how much work the second reading of declarations costs. The [main table](README.md#how-much-work-went-away) counts visits to code that no longer exists. Here the denominator is the number of tokens **consumed by ordinary C lowering**. It includes the cost of large headers on both revisions. The numerator is the [estimated driver code instruction count](METHOD.md#count-the-work) for the whole compilation, including startup inside the instrumented driver. No hardware performance counters were available. This calculation gives neither instructions per cycle nor cycles per token.

| Corpus | Fresh tokens | Batch tokens | Fresh instructions/token, parent → head | Batch instructions/token, parent → head | Lowering calls | Multi-tile inputs |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| c-testsuite | 287,779 | 287,779 | 680.400 → 632.348 | 259.752 → 210.230 | 220 | 0 |
| musl | 5,015,282 | 5,034,441 | 481.379 → 434.103 | 189.980 → 140.195 | 1,334 | 1 |
| Lua | 565,822 | 565,822 | 530.927 → 493.652 | 344.573 → 306.141 | 33 | 0 |
| SQLite | 687,533 | 687,533 | 561.833 → 555.815 | 561.834 → 555.813 | 15 | 1 |
| SQLite shell | 198,769 | 198,769 | 576.699 → 567.482 | 576.701 → 567.475 | 5 | 1 |
| RAD Debugger | 3,795,979 | 3,795,979 | 361.123 → 356.511 | 361.123 → 356.511 | 74 | 1 |
| radbin | 1,018,772 | 1,018,772 | 331.599 → 323.046 | 331.599 → 323.047 | 22 | 1 |
| lnk | 1,193,589 | 1,193,589 | 489.249 → 482.055 | 489.250 → 482.056 | 24 | 1 |

The [work totals](checks/work.tsv) use separate token counts for the two invocation modes. Each number is the ratio of sums. A fresh compiler is launched even for a zero-length input, so averaging individual ratios would be misleading. Five musl inputs are empty. Each contributes its compiler instructions and zero tokens.

## How the counts were established

A [temporary print](expanded.sed) immediately after the single-threaded call to `wf_lower_tile` records the return value, the number of tokens offered, whether the source has multiple tiles and the preamble pool setting. The difference between offered and consumed records material carried over for later processing. It is excluded from the denominator. A second [print](source.sed) in the driver reports the start of each input, including empty sources. A source with four lowering calls therefore contributes one file and four token counts.

In a separate clean copy of **each** revision, use the [compiler and linker flags](METHOD.md#inputs-and-compilers). Append `-O0` to the host compiler's arguments for this diagnostic build. The Buster invocation still uses `-O2`.

```bash
sed -i -f "$R/expanded.sed" src/buster/compiler/unit.c
sed -i -f "$R/source.sed" src/buster/app/opt.c
clang "${host[@]}" "${flags[@]}" -O0 -fno-pie src/buster/app/opt.c -o buster-opt "${link[@]}"
"$W/compare" "$I" "$PWD" "$W/stats" obj "${sys[@]}"
QUIET=1 "$W/compare" "$I" "$PWD" "$W/fresh" obj "${sys[@]}"
QUIET=1 "$W/compare" "$I" "$PWD" "$W/batch" batch "${sys[@]}"
```

Give each arm its own output root. Check both fresh object sets against [the fresh hashes](hashes/objects.sha256), and the batch set against [the batch hashes](hashes/batched.sha256). For an input, add the first number on each `lowered` line to get `consumed`. Sum the second minus the first to get `deferred`. The two flag columns count calls with that flag set. The row key is the corpus and zero-based input number in [order](inputs.tsv).

The parent and the new compiler agree for each source on [fresh counts](checks/lowered.tsv), [batch counts by file](checks/batch-by-unit.tsv) and [batch totals](checks/lowered-batch.tsv). The fresh counts were also checked with reporting disabled. The preamble pool is off throughout. In musl the batch processes **19,159** more tokens than the fresh processes combined on **both** compilers. The [195 affected inputs](checks/musl-tokens.tsv) include 191 with a difference of 47. The other four are `iswalpha.c`, `iswpunct.c`, `towctrans.c` and `wcwidth.c`. The index column counts files from one, and the identifier ends in the zero-based number. `iconv.c` spans four calls and accounts for the 42-token change in the amount carried over. This distinction affects comparisons between invocation modes. It does not change the relative instruction deltas within either mode.

## Storage and name history

[Each of the 1,594 inputs](checks/tokens.tsv) uses exactly as much space in the optimizer token store as before. These are bytes actually used by the stored token streams in this run, including padding, summed across inputs. The frontend's separate counter is measured in tokens. The figures measure different resources.

| Quantity | Parent | Candidate |
| --- | ---: | ---: |
| Captured body tokens | 5,764,361 | 5,764,361 |
| Optimizer token bytes | 32,612,989 | 32,612,989 |
| Frontend deferred tokens | 1,973,664 | 1,973,664 |
| Saved binding versions | 40 | 41 |
| Name swaps | 4,466 | 4,842 |

Capture saves no optimizer declaration streams. A multi-tile source can still defer prototypes and record bodies in the frontend. B1 can overwrite the input buffers, so the frontend protects deferred tokens in its own storage even on a final tile. The [list trace](checks/lists.tsv) counts how often a deferred parameter list is actually read. Parameters in the new optimizer's statistics include space reserved for deferred definitions. This is a different quantity from requested full types.

For a separate diagnostic build apply [views.sed](views.sed) to `src/buster/compiler/{engine.h,lower.c,opt/capture.c}`. Its `front` lines add the frontend token count, binding count, parameter space and function count to the normal capture report. Its `recorded` lines identify the [saved versions](checks/name-history.tsv). For the three RAD files apply [floor.sed](floor.sed) after it to `opt/capture.c` to get the [initial state](checks/name-start.tsv) and [bounds](checks/name-bounds.tsv). Use [target.sed](target.sed) alone on a fresh copy of the candidate's `lower_c17.c` to identify [new target spellings](checks/target.tsv). These runs use the same diagnostic build and object checks as above. The [history experiment](history/README.md) explains the remaining difference of one version.

## One-thread control

Both pipe entry points in `unit.c` check that optimizer capture is inactive. In `src/buster/app/opt.c` capture disables the preamble pool. The [link test](checks/thread.txt) also checks actual invocations. Compile [thread.c](thread.c) twice, first as the program with `-DNEGATIVE_CONTROL -static -pthread -Wl,--wrap=pthread_create`, then as a plain object. The first binary must exit with status 97. For each revision, relink the original assembly and check the executable byte for byte against the ordinary driver. Add the object and `-Wl,--wrap=pthread_create` and rerun both quiet modes. All object hashes must match and no call may reach the wrapper. This detects use of the driver's existing worker creation path. It is independent of the [plain compiler identity check](hashes/drivers.sha256).

The [offline audit](audit.c) reads the source keys, counts, ratios, exceptions and object manifests without requiring the compiler checkout.
