# buster-opt's types come from the engine (O1 of buster#6202)

[The pull request](https://github.com/buster14a/buster/pull/7005), head `a123f711b7` over `main` at `9a3377c2fe`, which has #6997, #7004,
#7001 and #7011. `review/` has the patches of the four largest files at that head, for tools that get none from GitHub because of their size.

## Compile times on the 9700X

Head against `main`, whole comparisons by `wf_bench --sweep` at eight placements with two copies of each build. `sweep-cc/`, `sweep-opt/` and
`sweep-cxx/` have the reports, the manifests and the samples.

| | `buster-cc` | slowest place | `buster-opt` | slowest place |
| --- | ---: | ---: | ---: | ---: |
| sqlite3 | **1.0006** | 1.0052 | **0.9515** | 0.9544 |
| shell | **1.0000** | 1.0034 | **0.9553** | 0.9601 |
| lua33 | **1.0001** | 1.0034 | **0.8371** | 0.8406 |
| musl1336 | **0.9997** | 1.0023 | **0.6496** | 0.6553 |
| ctest220 | **1.0006** | 1.0046 | **0.8254** | 0.8300 |
| raddbg | **0.9995** | 1.0004 | **0.9448** | 0.9481 |
| radbin | **1.0000** | 1.0017 | **0.9288** | 0.9361 |
| lnk | **0.9988** | 1.0045 | **0.9490** | 0.9536 |

`buster-cxx` over the headers: **0.9998**, slowest place 1.0026.

## Run times of what `buster-opt` makes

`runtime/` has the profile that [docs/commands/ci.md](https://github.com/buster14a/buster/blob/main/docs/commands/ci.md) names: 25 interleaved pairs at each of
three placements, in three holds of the 9700X, with the drivers `base+0` and `head+0` of the sweep above. The kit is that of
[#5763](https://github.com/buster14a/buster-performance/tree/main/docs/measurements/wavefront-opt-tail-merge-5763-2026-12-27): `make.sh` builds, `hold.sh` runs
`trial.c` once, and `table.py` makes this table. p0 to p2 are ratios of medians in cycles.

| Program | p0 | p1 | p2 | cycles | time | instructions | limit |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| speedtest1 | 0.9875 | 1.0198 | 1.0072 | **1.0072** | 1.0069 | 0.9993 | 1.01 |
| speedtest1 (`main`, `-march=x86-64-v3`) | 0.9975 | 1.0082 | 0.9841 | **0.9975** | 0.9975 | 0.9996 | 1.01 |
| radbin | 0.9971 | 1.0083 | 0.9988 | **0.9988** | 0.9993 | 1.0000 | 1.01 |
| lua-arithmetic | 0.9776 | 0.9998 | 0.9944 | **0.9944** | 0.9934 | 1.0000 | 1.02 |
| lua-calls | 0.9991 | 0.9997 | 0.9975 | **0.9991** | 0.9996 | 1.0000 | 1.02 |
| lua-closures | 0.9948 | 1.0003 | 1.0013 | **1.0003** | 1.0009 | 1.0008 | 1.02 |
| lua-strings | 0.9993 | 0.9943 | 0.9968 | **0.9968** | 0.9977 | 1.0000 | 1.02 |
| lua-tables | 0.9997 | 1.0127 | 1.0017 | **1.0017** | 1.0017 | 1.0000 | 1.02 |

1,200 runs, all with every counter scheduled the whole time, and no program over its limit.

- **Only SQLite's programs differ.** Lua and `radbin` are the same files on both sides, so their rows show what the machine adds: up to 0.8% at one placement of
  `radbin`, and 2.2% of `lua-arithmetic`.
- `speedtest1` runs 0.07% fewer instructions, and its code is 1.3 KB smaller. The 1.0198 at one placement and 0.9875 at another come from where the code lies.
- Each run's answer is clang's. For the first program, `mix1`, that is checked once per build and placement.

## Objects at this head

`objects/` has every function whose machine code differs from that of `main` with #7001, of 43,302 in 2,532 units, with the number of its
instructions in both and the first two that differ. `scripts/objclass.py` makes the lists. At `-O1` 71 functions differ, 11 of them only in
an `xor %eax,%eax` that is gone in front of a call, and at `-O2` 572 and 13. Those 13 and 11 aren't in the lists. 518 of the 572 come from the
quick reader of local declarations, which `-O1` had before. The design document gives the reason for each kind
([O1's section](https://github.com/buster14a/buster/blob/a123f711b7/docs/c-types-and-constants.md)).

`buster-cc` makes `main`'s object for 2,392 of 2,394 units. The other two are `array_param.c`, where the qualifiers in a parameter's own
brackets count now, and `const_values.c`, which `main` refuses.

## What the reviews found

`programs/` has two programs in which a parameter got the value of a `const` object whose scope had ended:

| | clang, gcc | `main`, all drivers | this head |
| --- | --- | --- | --- |
| `next-function.c` | `5 8` | `5 4` | `5 8` |
| `block-prototype.c` | `206` (clang) | `106` | `206` |

`scripts/scopegen.py SEED COUNT DIR...` crosses eight ways to end such a scope with five ways to name a parameter like the object. It found the two
places that the first fix had missed. 1,100 programs are right with the branch and 500 with the joined head; `buster-cc` of `main` gets 129 of 700 wrong.

`scripts/attrsym.py` compiles 114 attributes on 8 kinds of declaration inside a function, with other declarations behind them, and compares the
symbols that `main` and this branch make. The 912 units have no difference in `buster-cc`, nor in `buster-opt` at `-O1` and `-O2`.

## Joins with open pull requests

`review/join-6997.py` and `review/join-7004.py` resolve the conflicts of head `523c148b80` with #6997 (`5fb81ca757`, which is on `main` now)
and #7004 (`94d722cd07`). `review/join-7001.py` does it for #7001 (`349ad009e1`) on top
of those two. Each runs on a tree with the merge's conflicts in it:

```sh
git merge --no-commit HEAD_OF_THE_OTHER
git checkout --conflict=diff3 -- $(git diff --name-only --diff-filter=U)
python3 join-6997.py .
```

`join-6997.py` also changes two places that git merges without a conflict and that are wrong then. #6997's `wf_fs_define` queues a
function's body, which the optimizer has to store. Its `wf_fs_record` keeps a structure's body, and the optimizer has to know which
functions came before it.

## What went, and what does its work now

Function definitions, counted from both revisions: `capture.c` had 125 and has 61, `b1.c` 273 and 268, `b1_c17.c` 42 and 31.

| What went | Its work | What does it now |
| --- | --- | --- |
| **capture.c: the table of types.** `wf_opt_intern_type`, `wf_opt_type_hash_*`, `wf_opt_make_{prim,ptr,array,func}`, `wf_opt_add_quals*`, `wf_opt_add_fn_sig`, `wf_opt_proven_extent`, `wf_opt_intern_str`, `wf_opt_type_from_wftype` | a type with its qualifiers, signatures and extents | the type's word and code. The rules are `type.c`'s, signatures are in `fn_sigs` |
| **capture.c: alias classes.** `wf_opt_default_tbaa` | a class for each load and store | nothing: no pass read it. The code that emits still has the parameter, and every caller gives 0 |
| **capture.c: lost qualifiers.** `wf_type_has_volatile_cold`, `wf_opt_volatile_type*`, `wf_opt_refine_ident_volatile_cold` | puts `volatile` back where the table had lost it | nothing: a code doesn't lose it |
| **capture.c: attributes.** `wf_opt_parse_attrs`, `wf_opt_strip_attr_name`, `wf_opt_record_attr`, `wf_opt_make_vector_cold` | 22 attributes of each name | `wf_attr_kind`, `wf_apply_attr_item_cold` and `wf_note_decl_link_cold`, which calls `wf_opt_note_attributes`. Only `noinline` (with `noipa` and `optnone`), `cold`, `returns_twice` and `target` had a reader |
| **capture.c: declarations.** `wf_opt_parse_decl_spec*`, `wf_opt_fast_base_spec`, `wf_opt_spec_*`, `wf_opt_parse_bracket`, `wf_opt_parse_ptr_quals`, `wf_opt_parse_*param*`, `wf_opt_param_declarator`, `wf_opt_parse_declarator*`, `wf_opt_decl_item_end`, `wf_opt_find_*`, `wf_opt_eval_const_leaf`, `wf_opt_record_{typedef_struct,struct_fields,file_decl}_cold`, `wf_opt_stream_*` | reads each declaration, structure and parameter list a second time | nothing: the engine has read them |
| **capture.c: reading them late.** `wf_opt_can_defer_decl`, `wf_opt_materialize_*`, `wf_opt_flush_pending_decls_cold`, `wf_opt_pending_decl_has_typeof` | puts that off until a name is used | nothing. In a batch, `demand.c` puts off the engine's own reading |
| **capture.c: names.** `wf_opt_log_name_raw_cold`, `wf_opt_puts_apart`, `wf_opt_set_ident_meta`, `wf_opt_ensure_ident_meta` | keeps the second type of a name for the functions that were stored before it changed | `wf_opt_log_name_cold`, which keeps the binding, the tag, the code, the alignment and the parameter list, as before |
| **b1.c.** `wf_b1_extract_opt_mem_meta`, `wf_b1_opt_*`, `wf_b1_v_opt_ty`, `wf_b1_v_alias`, `wf_b1_split_opt_ty_cold`, `wf_b1_*_opt_type`, `wf_b1_member_field_opt_ty_cold`, `wf_b1_field_opt_ty`, `wf_b1_scan_struct_opt_meta_cold`, `wf_b1_member_lookup_l2_warm` | takes flags and classes from the second type | `wf_b1_v_type`, `wf_b1_type_mfl`, `wf_b1_v_target`, `wf_b1_fn_type` and `wf_b1_address_code`, about 40 lines, on `type.c` |
| **b1_c17.c.** `wf_b1d_requested_align`, `wf_b1d_decl_attrs`, `wf_b1d_make_vector`, `wf_b1d_quals`, `wf_b1d_*_opt_*`, `wf_b1d_add_dim`, `wf_b1d_parse_{grouped,plain}_declarator`, `wf_b1d_declarator_is_grouped`, `wf_b1d_refuse_runtime_extents` | reads local declarations and type names | `wf_read_local_specs`, `wf_read_type_name_cold`, `wf_parse_decl_item_cold` and `wf_read_type_attr_cold`, as at `-O0`. `wf_b1d_take_attributes` refuses what B1 has no code for |
