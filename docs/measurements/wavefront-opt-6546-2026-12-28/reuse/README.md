# Which file-scope types does the optimizer request?

The [SQLite shell review](https://github.com/buster14a/buster/pull/6786#issuecomment-8173420132) asks whether most declarations set aside in a unity file eventually have to be read. This compiler stores **zero extra file-declaration token spans** for optimizer capture. It can still pay to translate a frontend type for B1. The table counts these translations, with one row per identifier in each translation unit before the first stored function is lowered. Redeclarations of a name count once. A declaration with three names can count three times. This differs from the [reader visits](../totals.tsv) which count the old parser's calls.

| Inputs | File names | Parent typed before B1 | Full type requested | Only result requested | Neither | Frontend parameter lists pending → read | Lazy records → laid out |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| c-testsuite | 13,514 | 12,634 | 313 | 102 | 13,099 | 6,110 → 93 | 467 → 18 |
| musl | 294,309 | 288,965 | 2,524 | 3,335 | 288,450 | 226,622 → 2,975 | 10,485 → 715 |
| Lua | 18,811 | 18,679 | 456 | 1,560 | 16,795 | 11,292 → 948 | 1,423 → 358 |
| SQLite | 5,161 | 5,157 | 501 | 2,022 | 2,638 | 1,952 → 27 | 230 → 169 |
| SQLite shell | 2,142 | 2,138 | 255 | 511 | 1,376 | 1,183 → 204 | 111 → 42 |
| RAD Debugger | 18,948 | 18,942 | 3,531 | 1,059 | 14,358 | 8,896 → 401 | 1,344 → 872 |
| radbin | 10,958 | 10,952 | 971 | 318 | 9,669 | 7,513 → 187 | 598 → 327 |
| lnk | 12,178 | 12,172 | 1,893 | 780 | 9,505 | 7,636 → 344 | 803 → 549 |
| **Total** | **376,021** | **369,639** | **10,444** | **9,687** | **355,890** | **271,204 → 5,179** | **15,461 → 3,050** |

All 376,021 candidate entries start without a projected type. Each of the 10,444 full requests caused a single resolution in this run. [Independent function counts](../totals.tsv) give the same total. The names in “neither” can still be used by the frontend or by consumers that work entirely on its types. For example, a typedef in the declaration of a global need never be projected separately for B1. Parameter lists and record layouts count different operations and can overlap with full or result-only requests.

**SQLite shell.** Of the 1,217 function names without a captured definition, 29 needed a full projection and another 184 only a result. Of 570 with a captured definition, those counts are 116 and 327. The other full requests are 66 typedefs and 44 objects. **SQLite.** Of 1,973 function names without a captured definition, the counts are 3 and 25. Of 2,569 with one, 184 and 1,997. Another 216 typedefs and 98 objects needed full projection. Keeping a fast direct-call path matters even on unity inputs.

## Reading the tables

* [names.tsv](names.tsv) has the breakdown by kind. `initial` counts a nonzero cached type on the final binding at the start. `full` counts names for which the candidate resolved any visible version. `resolutions` counts all these requests, including repeats. `result_only` counts names that only went through the return path. These last three columns are instrumented only in the candidate. A parent zero there has no meaning.
* [lists.tsv](lists.tsv) counts nonempty list entries in the frontend's lazy storage. `stored` includes superseded lists. `read` counts distinct entries reaching the frontend reader, and `calls` all its invocations for these lists. `early` counts those reached before the first stored function is lowered. `pending` requires a live binding at that boundary, and `pending_read` counts how many of those reach the reader. A further 30 lists are read earlier in RAD Debugger, for 5,209 in total. The parent's separate B1, inline and fallback readers are only in the [all-reader trace](../checks/lists.tsv).
* The two record counts use the frontend lazy flag at the boundary and check it again at the end. `functions` and `emitted` count captured functions and those with the emitted flag. The `extra` columns detect type lookups outside the initial name set. Both stayed zero. [units.tsv](units.tsv) gives all the underlying rows.

## Reproduce

In separate disposable copies of the pinned source snapshots, add [reach.h](reach.h) with `-include reach.h` and `-I"$R/reuse"`. In `src/buster/compiler/opt/capture.c` include [start.inc](start.inc) immediately after the assignment of `s->name_max = 0u;` with the comment “nothing is declared any more”. Include [finish.inc](finish.inc) immediately before finalizing capture telemetry. In `src/buster/compiler/lower.c` add `reach_read[pidx] += 1u;` after the call to `wf_parse_fn_params_cold(eng, base, rp_pos + 2u, lp.ret_type, &pr)`. Each site occurs once per snapshot.

In the candidate only, add `reach_result[id] += 1u;` at entry to `wf_opt_binding_type`. Immediately after `type = wf_opt_binding_type(eng, id, wf_val_type(bind));` in `wf_opt_resolve_ident_cold`, add `reach_full[id] += 1u;`. Repeated calls that need only a result still count once in that name's column. The two hooks run together when the full type is needed. The report classifies each name by its most demanding use.

Use the [regular build instructions](../METHOD.md) with a final host `-O1` for both diagnostic drivers and run `compare` in `obj` mode with target `-O2`. Check both directories against [the release objects](../hashes/objects.sha256). Run one compiler process per input, as the counters are process local. From the unpacked measurement directory, build and run the reader with the two output directories.

```bash
clang -O2 -std=c17 -Wall -Wextra -Werror reuse/report.c -o "$W/report"
"$W/report" "$BASE_OBJECTS" "$HEAD_OBJECTS" > reuse/units.tsv
```
