# Wavefront Opt K-Match: fold choices at multi-use values, step 0 census (buster#5695)

- **Issue:** [buster14a/buster#5695](https://github.com/buster14a/buster/issues/5695) (part of #5520; pairs with #5678 and #5620)
- **Date:** 2026-12-21
- **Where:** a 4-CPU cloud container, offline. No timing is involved: every number here is a count from the IR, from
  B2's own K-Match/K-RA output, or from an x86-64 length model, so the 9700X was not used.
- **Revision:** buster `e5323c4bbd6ec59f2962a53df7563e0db8234e18`. `c_wavefront_opt_b2_soa.c` and `c_wavefront_opt_b2.h`
  are unchanged since the issue's `611c174`.
- **Verdict: kill criterion met.** Under an area-flow choice, with K-Match's own fold forms and the one-use limit
  lifted, the difference from today is **0.370% of weighted mops and 0.281% of bytes on `sqlite3.wfir`**, and
  **0.014% of weighted mops and 0.008% of bytes on `luaV_execute`**. Both corpora are under the 1% line on both
  measures, so the census closes the issue.

## Inputs

The `WFIRBIN1` dumps were made with `wf_opt_b1_test --dump-bin` at `e5323c4`, using `wf_gates`' arguments
(`tools/wavefront/wf_gates.c`), on SQLite 3.53 from `tools/ci/fetch-corpus.sh` and Lua 5.4.8 (archive SHA-256
`4f18ddae…629ae`). Their row and function counts match the
[B2 record](https://github.com/buster14a/buster-performance/blob/19d1fc8f04dd70230203e8f32451761cb26a7f76/docs/measurements/wavefront-opt-b2-5523-2026-12-20/README.md)
(282,115 rows and 2,544 functions; 17,121 rows and 32 functions), and B2's `--verify` passes on both. Their SHA-256s
differ from the record's, because B1 front-end commits have landed since its base (`61e5062`), for example `ab3b08d`,
`47c6940`, `30edc72` and `2fa36e3`. On `sqlite3.wfir` the quality line differs from the record's Arm B row only in
pmops (236,754 against 236,801) and `w_mops` (9,896,614 against 9,897,210). `lvm.wfir` matches the record on every
field (`b2_verify.txt`). `raddbg.wfir` was not made: the kill criterion names only `sqlite3.wfir` and `luaV_execute`.

| File | SHA-256 |
|---|---|
| `sqlite3.wfir` | `41f9535ee1f61294751fffb2550e20cf2e2b72ce8f13416845050820e9e437b8` |
| `lvm.wfir` | `a4664e732952c15b76323d20387391beea171a1d680659ad46427c3aad99f1bc` |

The dumps are 12 MB and 0.7 MB. They are not committed; the commands below rebuild them.

## Method (`fold_census.c`)

For each function the tool runs B2's K-LiveDCE, K-Match and K-RA, exactly as `wf_b2_soa_run_func` does. It keeps
K-LiveDCE's use counts from before K-Match consumes them, then classifies every live row with 2 to 4 uses and prices
two covers:

- **R**, the row as its own instruction, with every user reading its register: today's choice for loads, PTRADDs,
  SHL indexes and compares with two or more uses;
- **F**, the row folded into each user, as a memory operand, a `base+index*scale+disp` address, an `imm32`, or a
  compare inside `jcc`/`cmov`. F is legal only when **every** use is a fold form K-Match already has, under the
  legality K-Match applies today: same block, row before user, no live barrier between (`live & bar`), operand
  widths, an ICMP folded into a `COND_BR` for `CMP_RM`, and so on. Phi and call uses are never fold forms.

The area-flow choice takes F wherever F is legal and has fewer mops, with bytes as the tie-breaker. The table also
gives a bytes-first choice. Mops are virtual mops, each of which maps to one physical mop. They are weighted by
`10^min(depth, 4)` of the row's block. The denominator is B2's `w_mops`: block pmops, plus edge moves and
critical-edge stubs at the smaller depth of their two blocks. It reproduces B2's own `w_mops` exactly (9,896,614 and
13,906,518). Bytes come from an x86-64 length model of the forms involved. The `.text` denominator applies the same
model to every pmop, edge move and stub, with every branch counted short and no prologue or epilogue, so it is low and
the byte shares are high.

## Census item 1: live rows with 2 to 4 uses, and what today's rules do

`sqlite3.wfir` (2,544 functions):

| Kind | 2 uses | 3 uses | 4 uses | Weighted rows | Today |
|---|---:|---:|---:|---:|---|
| load | 643 | 334 | 188 | 24,529 | own load; users read the register |
| address: PTRADD | 1,699 | 100 | 72 | 53,207 | own `LEA`; users use `[reg]` |
| address: SHL by 0..3 | 0 | 0 | 0 | 0 | (would be own `SHL`) |
| compare (ICMP/FCMP) | 5 | 0 | 0 | 5 | own `CMP`+`SETCC`; each user `TEST`+`Jcc`/`CMOV` |
| constant, imm32 | 135 | 33 | 8 | 2,633 | imm32 in every user that takes one; `MOV` only if some user cannot |
| constant, imm64 | 0 | 0 | 0 | 0 | (would be own `MOV r64, imm64`: no other cover exists) |
| alloca / symaddr | 172 | 203 | 138 | 513 | frame or rip address in every memory user; `LEA` only for another use |

`luaV_execute`:

| Kind | 2 uses | 3 uses | 4 uses | Weighted rows |
|---|---:|---:|---:|---:|
| load | 148 | 6 | 0 | 160,300 |
| address: PTRADD | 17 | 19 | 14 | 67,100 |
| address: SHL / compare / constants | 0 | 0 | 0 | 0 |
| alloca / symaddr | 70 | 39 | 7 | 116 |

Two of the issue's four cases hardly occur, because B1 builds IR without CSE. Each use gets its own ICONST, and
compares and index shifts are rebuilt where they are used. On `sqlite3.wfir` that leaves no 64-bit constant and no SHL
index with two or more uses, and 5 compares. Constants that fit imm32, and frame or rip addresses, already get
"fold into each user that can take it", which is the area-flow cover: their mop difference is 0 by construction.

## Census item 2: the two covers and the difference

`F-legal` counts rows where every use is a fold form. `x-blk` counts rows refused only because a user sits in
another block. `x-form` counts rows refused because some use is not a fold form. Deltas are F minus today, under the
area-flow choice; bytes-first is in `census_*.txt`.

| Corpus / kind | F-legal | x-blk | x-form | Δ mops | Δ weighted mops | Δ bytes |
|---|---:|---:|---:|---:|---:|---:|
| `sqlite3.wfir` load | 0 | 64 | 1,101 | 0 | 0 | 0 |
| `sqlite3.wfir` PTRADD | 1,446 | 16 | 409 | −1,452 | −36,597 | −2,613 |
| `sqlite3.wfir` compare | 5 | 0 | 0 | −10 | −10 | −20 |
| `sqlite3.wfir` imm32 constant (register for all) | 176 | 0 | 0 | 0 | 0 | −10 |
| **`sqlite3.wfir` total** | | | | **−1,462** | **−36,607 of 9,896,614 (0.370%)** | **−2,643 of 940,913 (0.281%)** |
| `sqlite3VdbeExec` (part of the above) | | | | −78 | −20,211 of 2,436,347 (0.830%) | −110 of 61,537 (0.179%) |
| `yy_reduce` (part of the above) | | | | −15 | −24 of 7,809 (0.307%) | −30 of 27,425 (0.109%) |
| `lvm.wfir` total | | | | −13 | −2,020 of 13,925,693 (0.015%) | −26 of 58,775 (0.044%) |
| **`luaV_execute`** (load 0 legal of 154; PTRADD 2 of 50) | | | | **−2** | **−2,000 of 13,906,518 (0.014%)** | **−4 of 49,359 (0.008%)** |

Why multi-use loads never fold: across `sqlite3.wfir`'s 1,165 loads with 2 to 4 uses, the first use that refuses is
a phi or call argument in 652 rows. In 190 it is a PTRADD and in 75 a LOAD: the loaded value is a pointer used as an
address base, and x86 has no memory-indirect operand. In 49 it is a STORE, which stores the value or uses it as an
address. In 73 it is an ICMP outside the `COND_BR` form that `CMP_RM` needs. Another 17 refuse at some other op (SUB's
left operand, a narrow AND, TRUNC, PTRTOINT, RET), and the remaining 45 `x-form` rows are refused by a barrier
between the load and a user. The 64 `x-blk` rows would become legal only by giving up the same-block rule that
K-Match uses for loads today. `lvm.wfir` looks the same: of its 168 such loads, 100 have a phi or call use, 44 are
stored, and 15 feed a MEMCPY.

Almost all of the difference is one rule: a PTRADD whose every use is a load or store address in its own block. It is
1,446 rows on `sqlite3.wfir`, one `LEA` each, and it is concentrated in `sqlite3VdbeExec` (0.83% of that function's
weighted mops). That gain needs no area-flow column: one predicate on K-Match's existing user-to-operand pass would
do. It is still under the kill line, and the census does not price its one cost, register pressure. F keeps the
PTRADD's base live until its last memory user, so the mop saving is an upper bound. K-RA would have to run with the
rule to price the pressure.

## Limits

- Register pressure is not modeled, as above. The issue's "depending on pressure" cases cannot change the verdict:
  every pressure effect could only shrink F's saving, which is already under 1%.
- The byte model is an estimate. Numerator and denominator come from the same model, and the denominator leaves out
  prologues and long branches, so the byte shares are, if anything, overstated.
- `raddbg.wfir` was not measured.
- If a CSE or GVN pass lands before K-Match (#5520's middle end), multi-use compares, constants and index shifts stop
  being rare, and this census should be run again. The tool takes any `WFIRBIN1` dump.

## Reproduce

```sh
# buster at e5323c4, corpora from tools/ci/fetch-corpus.sh (SQLite) and lua-5.4.8.tar.gz
F="-std=c17 -O2 -march=native -fno-strict-aliasing -Isrc -Itools/wavefront"
clang $F tools/wavefront/wf_opt_b1_test.c -o b1 -lm
clang $F tools/wavefront/wf_opt_b2_test.c -o b2 -lm
clang $F fold_census.c -o fold_census -lm
./b1 --file corpus/sqlite/sqlite3.c --require-fn sqlite3VdbeExec --require-fn yy_reduce --min-cov 90 \
    --dump-bin sqlite3.wfir -w -Icorpus/sqlite -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION
./b1 --file lua/src/lvm.c --require-fn luaV_execute --min-cov 90 --dump-bin lvm.wfir \
    -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX
./b2 --dump sqlite3.wfir --verify; ./b2 --dump lvm.wfir --verify
./fold_census sqlite3.wfir --fn sqlite3VdbeExec --fn yy_reduce
./fold_census lvm.wfir --fn luaV_execute
```

## Files

- `fold_census.c`: the census tool. It includes B2's engine sources, as `wf_opt_b2_test.c` does.
- `census_sqlite3.txt`, `census_lvm.txt`: full output, with both choices and the refusal histograms.
- `b2_verify.txt`: B2's `--verify` quality lines on the regenerated dumps.
- `b1_dump.txt`: B1's dump summaries.
- `sha256.txt`: dumps, tool, Lua archive and `sqlite3.c`.
