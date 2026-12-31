# What the instruction estimate counts

[Results](README.md) · [Method](METHOD.md) · [Per-function counts](profile/) · [Sums](profile-totals.tsv)

The primary comparison uses [one assembly counter](../blocks.c). A diagnostic build keeps a different counter for every assembler function. The sum reproduced the primary count **for each of 1,594 fresh processes and each of eight batches on both revisions**. Every object still matched. This gives a breakdown of work inside this compiler build. It does not assign cycle costs or recover the source-level cost of an inlined call.

## Where work moved

[The grouping script](profile.awk) names the functions in each set. It checks that symbols attributed to the old reader have zero visits on the new side, and vice versa. The two shared constructors have their own column. Inlined instructions belong to the function that contains them. The remainder includes frontend work, B1, code generation, driver code and any inlined parts of the change.

| Batch | Removed reader | New projection and bookkeeping | Change in `wf_opt_intern_type` and `wf_opt_make_func` | All other changes | Net |
| --- | ---: | ---: | ---: | ---: | ---: |
| [c-testsuite](profile/batch-ctest220.tsv) | −5,720,747 | +446,458 | −310,802 | +134,261 | −5,450,830 |
| [musl](profile/batch-musl1336.tsv) | −94,909,665 | +5,593,355 | −5,439,161 | −31,665,280 | −126,420,751 |
| [SQLite](profile/batch-sqlite3.tsv) | −6,571,409 | +2,811,140 | −635,085 | +28,482 | −4,366,872 |
| [SQLite shell](profile/batch-shell.tsv) | −2,545,476 | +700,591 | −234,316 | +150,706 | −1,928,495 |
| [All eight](profile-totals.tsv) | −182,985,583 | +25,065,252 | −12,657,638 | −20,985,209 | −191,563,178 |

One reason to keep the final column is that the compiler can move work across a function boundary. In musl, `wf_lower_tile` shrank by 38,910,758 counted instructions and `wf_fs_phrase_run` gained 28,470,675. Treating one symbol alone as the saving would be misleading. Conversely, the call and token counts in [the visit experiment](totals.tsv) are independent of inlining.

## Six fresh processes got more expensive

The [six larger counts](checks/negative.tsv) all occur on files without any optimizer file-declaration reads. Compare the [empty longjmp input](profile/obj-musl1336-0800.tsv) and [one function](profile/obj-musl1336-1223.tsv). Each of the five empty inputs rose by 156 estimated instructions. Both of the compiler's short string routines operate on 64-byte aligned blocks. The [per-block counters](profile/strings.tsv) show the same call counts and different paths through those routines.

| Change per empty input | Instructions |
| --- | ---: |
| `strlen` visits 21 more second blocks | +126 |
| `memchr` visits three more second blocks and takes the hit branch twice more | +36 |
| `wf_opt_intern_type` | +21 |
| `wf_engine_init_ex` | +1 |
| `wf_opt_init_cold`, `wf_opt_finish_unit_cold` and `wf_opt_codegen_end` | −28 |
| **Total** | **+156** |

The hit branch still checks the requested length. The counters alone cannot establish whether the search returned a pointer. For `__year_to_secs.c` the changes in the two routines are +126 and +28. All other code combined is down 14. The complete fresh-process delta is +140. The increase outside the declaration reader is included in the totals. There is no subtraction for empty files, startup, or layout.

The [first sample paths](checks/negative-path.tsv) differed from the paired experiment. Two estimates differed in absolute value by 14 and 56 instructions in both arms. This was caught by the offline audit. Repeating with the bulk experiment's driver and output paths reproduced its absolute estimates. Both runs give the same six changes. The [native check](checks/negative.tsv) counts 159 and 141 added instructions, respectively, using an uninstrumented driver.
