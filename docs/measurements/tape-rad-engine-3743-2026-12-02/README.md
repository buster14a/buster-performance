# The macro engine's X-macro lists: inert runs, plans where the engine reads a list, and lists kept from their second use (the RAD Debugger's units on the 9700X)

buster#3743's eleventh round, after buster#3947. The pull request's three commits (the tree measured as `eng8`):

1. `1875e1835` The engine's inert runs go to the tape together, spent lists left first (`front_engine_fast`); an invocation whole in the list the engine reads, with arguments that hold no macro's name, is written from its macro's plan (`front_engine_plan`, `front_plan_use_list`), made with the lists' macros enabled (`front_lists_enable`) at the macro's second use in an epoch; a `#` of one marker is a string each use makes (`front_stringify_later`); a variadic macro whose body doesn't use `__VA_ARGS__` has a plan; a use in the text that must refuse its plan makes none (`front_plan_refuses`). Its first commit alone is `c1b`.
2. `ba2a92e3a` An object-like macro whose body invokes a function-like macro is kept at its second use in an epoch until one of its kept expansions has been copied (`front_kept_later`).
3. `915626e9b` docs/tape-path.md's account and sqlite3.c's instructions' baseline.

The units are the frozen bundle of [tape-rad-9700x-2026-12-01](../tape-rad-9700x-2026-12-01/) and sqlite3.c. Release builds for `znver5`, timed under the 9700X's lock on CPU 2, five rounds at each of eight placements ([`bp-ab.sh`, `bp-shifts.sh`, `bp-build.sh` and `ab-sweep.py`](../tape-rad-directives-3743-2026-12-02/scripts/)); every sweep checks that each unit's object is the same bytes from every build (`objects.txt`; `lnk.c` has `__TIME__`, so its two builds' objects differ where their compiles straddle a second).

## Where the engine's time went

A census build (main with the inert runs, [`census4-full.patch`](scripts/census4-full.patch), [`measure-census4.sh`](scripts/measure-census4.sh)) clocks each use in the text that enters the engine by its macro, and each trial (a kept expansion's or a plan's) by its macro ([outputs](9700x/census4-out/)). In `radbin_main.c` the engine's clock is 10.37 M ticks:

- `CV_Reg_X64_XList(X)`, 701 entries used four times: 2.05 M ticks in the engine and 1.15 M in its plan's four trials, a plan no use could take (its argument `X` is a function-like macro's name). 31% together.
- 66 object-like lists of `dwarf.meta.h` and `rdi.h`, each used once between its X's definitions, expanded by kept-expansion trials: `DW_ExprOp_XList` 0.83 M ticks, `DW_AttribKind_XList` 0.28 M, `DW_SectionKind_XList` 0.22 M (seven uses), `RDI_DumpSubset_XList` 0.17 M and the others, some 2.2 M, 21%.
- In `raddbg_main.c` the largest hits, `ZYDIS_NOTMIN` (250 hits, 29 K ticks each) and the like, are invocations across a segment's end: their ticks are the next segment's lexing.

## Units of one list

A 750-entry list `REG_XList(X)` used the four ways the RAD Debugger uses `CV_Reg_X64_XList` ([units](units/)): `xl-paste.c` (an enum, `Reg_##CVN = C,`), `xl-plain.c` (`C,` into an array), `xl-str.c` (`case _ID: return str8_lit(Stringify(_N));`), `xlist.c` (all four), `xl-none.c` (the list defined, unused). User cycles at CPU 2, `perf stat -r 40`:

| unit | main | inert runs (`eng10`) | with plans (`eng2`) | the pull request (`eng8`) |
| --- | ---: | ---: | ---: | ---: |
| `xl-plain.c` | 1,466,150 | 1,385,993 | 949,047 | 1,043,912 (main 1,636,097 in its run) |
| `xl-paste.c` | 1,662,798 | 1,550,509 | 1,073,216 | 1,192,782 (main 1,837,869) |
| `xl-str.c` | 3,046,008 | 2,758,880 | 1,546,507 | 1,697,493 (main 3,333,848) |
| `xlist.c` | 5,158,782 | 4,618,479 | 2,811,168 | 3,009,880 (main 5,360,527) |

([`measure-xl2.sh`](scripts/measure-xl2.sh), [`measure-xl3.sh`](scripts/measure-xl3.sh), [`measure-eng8.sh`](scripts/measure-eng8.sh); the logs in [9700x](9700x/)). Before the plans, `xl-str.c`'s profile was `front_substitute` 21.7%, `front_engine` 21.3%, `front_emit` 6.2% and `front_macro_planned` 2.0%, the list's plan made and never taken ([report](9700x/xlist/report-xl-str.txt)). `eng8` makes each list's X plan at its second entry, so its first entry is the engine's: 749 of 750 entries take the plan.

## The steps

Each row is one sweep of eight placements, RAD's five units' user cycles, the first tree against the second:

| sweep | trees | the five | notable |
| --- | --- | ---: | --- |
| [sweep-eng10](9700x/sweep-eng10/summary.txt) | inert runs (`eng10`) / main | -0.95% | every unit -0.6% to -1.0%; sqlite3.c +0.03% |
| [sweep-eng2](9700x/sweep-eng2/summary.txt) | plans in lists, refused plans not made (`eng2`) / `eng10` | -0.82% | `radbin_main.c` -2.0%, `lnk.c` -1.6%; sqlite3.c +0.32% |
| [sweep-eng3](9700x/sweep-eng3/summary.txt) | every object-like macro kept from its second use (`eng3`) / `eng2` | -0.41% | `radbin_main.c` -1.4%; `metagen_main.c` +0.46%, `raddbg_server_main.c` +0.53% |
| [sweep-eng4](9700x/sweep-eng4/summary.txt) | plans at the second use, # only in list plans, only bodies of 32 tokens or more kept later (`eng4`) / `eng3` | +0.29% | `radbin_main.c` +0.84%, `metagen_main.c` -0.38% |
| [sweep-eng5](9700x/sweep-eng5/summary.txt) | kept later until a kept expansion is copied (`eng5`) / `eng3` | +0.54% | see below |
| [sweep-eng6](9700x/sweep-eng6/summary.txt) | spent lists left before the fast steps (`eng6`) / `eng3` | -0.53% | `radbin_main.c` -1.5%; `metagen_main.c` +0.66% |
| [sweep-c1](9700x/sweep-c1/summary.txt) | `eng6` without the object-like delay (`c1`) / `eng6` | +0.71% | |
| [sweep-eng7](9700x/sweep-eng7/summary.txt) | one test for the fast steps, plans only at a name before `(` (`eng7`) / `eng6` | -0.13% | |
| [sweep-whole7](9700x/sweep-whole7/summary.txt) | `eng7` / main | -2.81% | |
| [sweep-whole8](9700x/sweep-whole8/summary.txt) | the pull request (`eng8`) / main | **-2.95%** | below |
| [sweep-c1b](9700x/sweep-c1b/summary.txt) | its first commit (`c1b`) / `eng8` | +0.83% | the second commit's share |

The sweeps ran over some hours with the host's kernel cycles moving between them (8 to 19 M a compile), so only each sweep's own pair compares to the digit. Two of the steps were mistakes found by them:

- **`eng5`: the plans stopped.** With a plan made at a macro's second use, the first `X` of a list went to the engine; when its expansion was spent, the run's `front_next` left that list and read the next entry's `X` for the engine in the same step, so no later entry reached the plans (counters: `seen 1, scanned 0` on a 750-entry list). `eng6` leaves spent lists before the fast steps look at the top list.
- **`eng6`: every step called the fast steps.** The inert scan and the plan path were called at each of the engine's steps, 53,257 times on `metagen_main.c` for some 500 plan uses, mostly in trials and argument runs where neither applies. `eng7` tests the shared conditions once where the engine steps.

The policy for an object-like macro's first use in an epoch (kept then, or the engine's and kept at the second): keeping every one at its first use (main) costs the RAD Debugger's object-like lists a trial each; delaying every one (`eng3`) cost the small units 0.4% to 0.5% (their system headers' macros expanded by the engine at each epoch's first use); delaying bodies of 32 tokens or more (`eng4`) gave back half of `radbin_main.c`'s gain (`rdi.h`'s lists are short); delaying until a kept expansion has been copied (`eng5`, `eng6`) still cost the small units their system headers' macros' first epoch. `eng8` delays only a body that invokes a function-like macro, until a kept expansion of it has been copied: 0.83% of the five, the small units within 0.1%.

## The pull request against main

[sweep-whole8](9700x/sweep-whole8/summary.txt), every object the same bytes:

| unit | user cycles, main | `eng8` | | instructions |
| --- | ---: | ---: | ---: | ---: |
| `metagen_main.c` | 48.11 M | 47.85 M | -0.54% | 143.22 M to 141.54 M |
| `raddbg_server_main.c` | 54.58 M | 54.35 M | -0.42% | 160.47 M to 158.76 M |
| `radbin_main.c` | 89.58 M | 83.78 M | -6.5% | 284.30 M to 251.56 M |
| `lnk.c` | 106.96 M | 102.88 M | -3.8% | 313.74 M to 289.77 M |
| `raddbg_main.c` | 315.53 M | 307.78 M | -2.5% | 1,177.44 M to 1,135.59 M |
| the five | 614.77 M | 596.64 M | -2.95% | 126.14 ms to 122.62 ms |
| `sqlite3.c` | 67.35 M | 67.49 M | +0.2% | 168.50 M to 168.64 M |

`measure-compile`'s count for sqlite3.c's tape compile, as the 9700X's gate takes it: 168,643,519 (main 962a5c53f: 168,497,965; [`measure-eng8.log`](9700x/measure-eng8.log), [`measure-eng4.log`](9700x/measure-eng4.log)).

## Tests

- **Objects**: every build's objects for the five units and sqlite3.c, plain and `-g`, are main's bytes, and none leaves the path (`BUSTER_TEST_TAPE_BAILS`); the X-list units' too.
- **test-tape** has a new program, "X-macro lists the engine reads with plans" ([`lists_test.c`](scripts/lists_test.c), run by [`main_drv.c`](scripts/main_drv.c) for its result): pastes into an enum and a switch; `#` through two levels, of an argument with odd spacing, of a string, of an empty one; a paste that makes a macro's name and an argument that is one; variable arguments unused and read by an invocation; X naming its own list, painted inside it and expanded where X is used outside it; a body that uses no parameter; an object-like list of 63 tokens used twice in an epoch. clang 23.1 gives 34427081183999 at `-O0` and at `-O2` with `-fwrapv`, and under its undefined-behaviour sanitizer.
- **A fuzzer** of random X-macro lists ([`lists_fuzz.py`](scripts/lists_fuzz.py)), main's compiler against the new one: function-like and object-like lists, in the unit's file or a system header; X bodies that paste, stringify (directly, through STR, XSTR), call helpers, name the list itself, end with a function-like macro's name; arguments that are names, numbers, strings, empty, several tokens, parenthesized commas, macros' names; uses in enums, string tables, sums, switches, inside other macros' arguments and in `#if` lines. Verdict, status, stderr and object compared, with `-w` and without. On the pull request's build, eight seeds of 500 units: 2,039 written by the path, none different ([final-8-seeds.txt](fuzz/final-8-seeds.txt)).
- **Planted faults**, one at a time in a committed tree ([`faults_lists.py`](scripts/faults_lists.py), [`faults_lists2.py`](scripts/faults_lists2.py)): the plan's met macros not checked against the lists being read (F1); the plan made with those lists' macros disabled (F2); arguments with macros' names taken (F3); a paste's made macro name taken (F4); variable arguments used and still planned (F5); the invocation's `)` left unread (F8); a multi-token argument's last token dropped (F9); a `#` of more than one token planned (F10); a seen macro's kept expansion taken as made (F11) and its plan (F12); a spent list's macro left disabled (F13). The [first campaign](faults/campaign1.log) (on `eng3`'s tree, the fuzzer before it was aimed) found five and missed F2 and F4, whose units the fuzzer then made more often (lists that name themselves, X used outside its list, the names `pre_ ## a` makes declared). The [second](faults/campaign2.log) (on `eng6`'s tree, whose faulted code is the pull request's) found all eleven: the fuzzer nine, the program eight (F5 only the program, F3, F9 and F10 only the fuzzer; F12's compiles ran to the fuzzer's timeout and the program's died of SIGSEGV).
- `check-call-graph` allows one new recursion, the engine making a plan's trial (`front_engine`, `front_engine_fast`, `front_engine_plan`, `front_macro_planned`, `front_macro_isolated`), two levels deep since the trial's engine makes no plan; `test-call-graph` passes. The Clang Static Analyzer, with CI's `vector` flags, finds nothing in `c_tape.c` and `c_tape_g.c`.

## Files

- [scripts](scripts/): each tree's patch against main 962a5c53f (`eng1-src.patch` is `eng10`'s), the measurement scripts, [`make_c1.py`](scripts/make_c1.py) (the first commit's file from the final one), the fuzzer, the fault campaigns, the directed program.
- [9700x](9700x/): each sweep's `runs.tsv`, `summary.txt`, `objects.txt` and host snapshots, the X-list units' counters and profiles, the census outputs, the measurement logs.
- [units](units/): the X-list units.
