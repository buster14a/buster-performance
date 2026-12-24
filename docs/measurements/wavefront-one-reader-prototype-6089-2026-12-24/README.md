# One reader for `-O0` and `buster-wf-opt`: the prototype

Step 4 of [buster#6089](https://github.com/buster14a/buster/issues/6089): slices 2 to 6 of
[the design](https://github.com/buster14a/buster/blob/main/docs/wavefront-one-front-end.md), built and timed before
anything of it is decided. `prototype.patch.xz` applies to `main` at `a4b4b48fd`, which has the inliner (buster#6251) and
the initializers' walk (buster#6233). [What the design rests on](../wavefront-one-front-end-6089-2026-12-23/README.md) is
the record before this one.

| Question | Answer |
| --- | --- |
| How much faster is a compile? | 14.1% on `sqlite3.c`, 11.0% on `raddbg_main.c`, both at `-O2` |
| How much of the possible saving is that? | 93% and 92%. The checks and the names cost 2.2 M and 6.2 M cycles |
| Is an error lost? | None that I know of, in 144 that could be and in the lists below |
| Do programs run as fast? | The objects of 1,348 files are the same |
| What still reads C twice? | At compile time nothing. In the source, B1's own readers: 6,354 lines, 6,111 before |

## Compile time (`results/timing.txt`, `results/hold-*.txt`)

Ryzen 7 9700X, user and kernel cycles in millions. Means of four placements (0, 528, 1,056 and 1,584 bytes, in
`WF_PAD_BYTES` and `BUSTER_WF_HOT_PAD_BYTES`), each the median of 21 rounds (`sqlite3.c`) or 13 (`raddbg_main.c`) in
rotated and mirrored order. All builds write the same object.

| Build | `sqlite3.c` | | `raddbg_main.c` | |
| --- | ---: | ---: | ---: | ---: |
| `main`, `a4b4b48fd` | 222.7 | | 631.1 | |
| **the prototype** | **191.4** | **-14.1%** | **561.4** | **-11.0%** |
| `main` without the first lowering, and without its errors (`scripts/control.patch`) | 189.2 | -15.0% | 555.3 | -12.0% |
| the prototype with the names of the end of the file | 190.9 | -14.3% | 560.8 | -11.1% |
| the prototype without its checks | 191.9 | -13.9% | | |
| `main` with a first lowering that encodes nothing, #6089's second way (`scripts/first-lowering-without-code.patch`) | 220.1 | -1.2% | | |
| `2f5b6515f`, #5520's baseline | 254.0 | +14.1% | | |

Before the inliner was merged, on `626b6db2c`: 226.7 and 195.2 (-13.9%) for `sqlite3.c`, 639.4 and 569.9 (-10.9%) for
`raddbg_main.c` (`results/before-the-inliner/`). The timed commit is the last but one: the last adds two checks in cold
code and one test of an argument's type to a call.

**The design's limits**

| It fails if | Prototype |
| --- | --- |
| its overhead comes within 2.5 M cycles of the saving of 33.5 M | overhead 2.2 M |
| B1's hot code passes 24 KiB | 23,321 bytes, without `vzeroupper` (22,404 on `main`) |
| `wf_cc.o` changes | the same bytes |
| the names cost more than 1% | 0.25% and 0.1%, which is within the noise |

## What it is

- **One text for both walks:** `c_wavefront_walk_expr.c` and `c_wavefront_walk_body.c` are included twice.
- **B1 checks while it reads.** It only has to notice that something is wrong. Then `-O0`'s copy of the reader reads that
  function again and words the error, so both drivers say the same. If it finds nothing, the function gets `-O0`'s code.
- **Where B1 steps over tokens** (an `asm`, an association that `_Generic` doesn't choose), `-O0`'s copy checks the function.
- **Names as of the definition** are an undo log. A declaration that changes what a name means writes the old meaning down
  if a function that is stored already uses the name. While a body is read, the log's entries behind its definition are
  exchanged with the tables. `sqlite3.c` needs 47 entries, `raddbg_main.c` 10, so an exchange is rare.
- **The inliner** reads each callee with the names of the callee's definition.
- **What the reader refers to** is noted while it reads, so a function that only dead code names is still checked.

**Not built:** the list of typed operations. The two walks share 263 lines, with 286 lines around them for the IR and 592
for `-O0`. B1's own readers of calls, members, declarations and initializers stay as they are (`results/readers-*.txt`).

## Errors (`results/units.txt`)

A unit is lost if `buster-wf-cc` refuses it and the prototype doesn't.

| List | Units | Refused by `buster-wf-cc` | Lost |
| --- | ---: | ---: | ---: |
| `wf_gates --fixture errors`, with 34 new units (six are accepted by both, buster#5564) | 835 | 829 | 0 |
| 37 kinds of operand with each operator, conversion and place (`errmat.py`), at `-O1` and `-O2` | 53,449 | 13,530 | 0 |
| declarations with an error that are parsed late, and each way to use one (`lazymat.py`) | 4,864 | 2,358 | 0 |
| 80 builtins with each kind of operand (`bimat.py`) | 14,973 | 7,301 | 0 |
| one unit for each kind of error that a body can have (`bodyunits.py`, `batch3.py`) | 1,108 | 554 | 0 |
| valid files with a token changed (`mutfuzz.py`) | 57,338 | | 0 |

- **Not counted as lost** is what the optimizer can do and `buster-wf-cc` can't: `__builtin_constant_p`, `memcpy`, `memset`,
  `memmove` and `alloca` as builtins, `break` in a statement expression, a local aligned to 32 bytes in a variadic function.
- **Newly refused** are names that are used before their declaration and incomplete types. clang refuses all 59 such mutants.
- **Which checks the lists reach** (`sitecov.py`): `buster-wf-cc` raises an error at 810 places. The lists reach 311 of them.
  273 others aren't in bodies, 139 are limits, and 87 are left (`results/checks-not-reached.tsv`).
- **That method paid off.** The suites of slice 1 passed long before the prototype was right. Asking which checks no
  unit reached found ten more kinds that it lost, the last of which `main` loses as well: a bad argument of a builtin, a
  missing statement at a body's end, as in `if (a) }`, a missing comma in a vector's braces, a bad parameter of a
  function that is only used as a value, `sizeof` of a variable array in a constant, `void ?: void`, `va_copy` with one
  argument, an attribute for a type, a wide string in parentheses for a `char` array, and a scalar for the struct
  parameter of an inlined function. The suite has them now.
- **One was no error but a limit:** `-O0` refuses a frame of 2 GiB. K-Emit didn't check that and made a negative `sub rsp`.
- **A check that is too strict isn't free.** The function then gets `-O0`'s code, with its faults. A check for scalars passed
  to structures caught `bind` and `connect`, whose parameter is a transparent union, and `-O0` passes that wrong
  (buster#6261). Only comparing the objects showed it.

Faults of `main` that came up: buster#6253, buster#6256 (with a comment) and buster#6258.

## Names (`results/names-*.txt`)

`namecheck.py` compares what each identifier of each body means where the function is defined and where it is read. Of
2,491,857 names in SQLite, Lua, the RAD Debugger, c-testsuite and the fixtures, none differs. Without the log 399 do.
`orderfuzz.py` puts declarations in random orders and compares with clang: 4,856 units, no false refusal and no other value.

## Everything else

- **Objects** (`results/objects.txt`): the same as `main`'s for `sqlite3.c` at `-O1`, `-O2`, `-O3` and `-Os`, Lua's 33 files,
  musl's 1,309 and the RAD Debugger's 5, with `--opt-verify` on SQLite.
- **`wf_gates`** passes in full (thirteen gates).
- **Sanitizers:** the lists above under ASan and UBSan without a report from the prototype's code. UBSan has one from
  `main`'s: a product of array sizes that overflows (`c_wavefront_opt.c`). SQLite, Lua and the fixtures under MSan: one
  report, in the lexer, as on `main`.
- **Limits** (`limits.py`): 615 programs at and above the reader's limits, no wrong value and no crash.

## Files

`scripts/` has the lists, the checks and the timing (`build7.sh`, `hold7.sh`, `report7.py`). They have this session's paths in
them. `results/profile-*.txt` are samples by function, 500,009 instructions or cycles each, of 12 or 20 runs.
