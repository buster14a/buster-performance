# Which pages cost two faults

The [input](https://github.com/c-testsuite/c-testsuite/blob/5c7275656d751de0e68b2d340a95b5681858ed07/tests/single-exec/00129.c) defines `s` as itself and then undefines it. It has no includes. The first three extra code faults in Trial 5 happen **before the compiler processes either directive**.

## The three instruction faults

Each cell gives the faulting virtual address followed by the base of its 4 KiB page. The instruction pointer equals the fault address in every one of these events. The last two columns give the new entry addresses. All addresses below are hexadecimal.

| First instruction in t5s | Pad 1584, IP / page | Pad 3696, IP / page | 64 KiB base | t6s at 1584 | t6s at 3696 |
|---|---|---|---|---|---|
| `wf_register_define` | `6ce630 / 6ce000` | `6cee70 / 6ce000` | `6c0000` | `6d2ba0` | `6d33e0` |
| `wf_register_define_ex` | `6bdf60 / 6bd000` | `6be7a0 / 6be000` | `6b0000` | `6d1fc0` | `6d2800` |
| `wf_pp_undef_id` | `6a1290 / 6a1000` | `6a1ad0 / 6a1000` | `6a0000` | `6d1550` | `6d1d90` |

These are fixed-address events 23–25 at both placements in [sites.tsv](sites.tsv). The [1584](trace/t5s-1584.log) and [3696](trace/t5s-3696.log) streams have the three events in all eight launches apiece. The [relink at 1584](trace/t6s-1584.log) and [3696](trace/t6s-3696.log) has none of them. Removing those three pairs from each t5s fixed-address sequence reproduces the t6s sequence exactly, including the other instruction pointers. [The reader](trace.c) checks every launch.

Linux can install neighbouring page mappings on a file fault. The 64 KiB columns group the observed first accesses using the host's fault-around granularity. These are ordinary 4 KiB pages. The [ELF map](sites.tsv) records the address, 4 KiB page, aligned window, section, file offset and executing function separately. A window is not a count of pages touched. For example, the new entries occupy several pages within `6d0000–6dffff`. The first observed fault there is already `wf_opt_driver_main` at `6d5300` or `6d5b40`, event 5. No second fault in that window appears in the relink.

### Why these three are early

At pad 1584, the [linked calls and jumps](branches.tsv) and [breakpoints](entries/t5s-1584.log) agree.

1. [`wf_opt_seed_predefs_cold`](https://github.com/buster14a/buster/blob/f52284f647/src/buster/compiler/opt/capture.c) defines `__SPMD_C__` through the optimizer's `wf_pp_define_cstr_line_cold`. The call at `6e4938` goes to the shared `wf_register_define`. Its jump at `6ce63c` enters `wf_register_define_ex`, which passes the work to `wf_register_define_prehashed`. All three first entries have the same return address, `6e493d`.
2. The optimizer handles `__NO_INLINE__` before defining `__OPTIMIZE__`. The call at `6e736b` enters the shared `wf_pp_undef_id` with return address `6e7370`. The [second pad](entries/t5s-3696.log) has the same path with return addresses `6e517d` and `6e7bb0`.
3. Only then do `wf_lex_tile` and `wf_lex_tile_core` run. The later `wf_unregister_define` for the source directive lies in `6c0000`, already reached through predefinitions. Moving only the three faulting entries would leave other called functions behind.

The matched private control has [its own optimizer entries](entries/t5p-1584.log). At 1584, `wf_register_define` is at `712b60`, `wf_register_define_ex` at `70de60` and `wf_pp_undef_id` at `70f720`. At [3696](entries/t5p-3696.log) they are `7133a0`, `70e6a0` and `70ff60`. Both windows already faulted in `wf_opt_cli_take` and `wf_opt_init_cold`. The private source directives later reach `wf_lex_hash_warm` and `wf_unregister_define` in the optimizer's `770000` and `780000` windows. The totals below include those faults.

## Accounting at both pads

Of 80 separate diagnostic launches, each arm has eight per pad. The fixed counts below held in every launch. The `.text` column counts faults whose **addresses** are in direct text. `.text_opt` counts optimizer text. In particular, when a fault on the optimizer entry also supplies adjacent direct code, it is charged once to the optimizer.

| Image | .text | .text_opt | Other executable | Executable total | Header and read-only | .bss | Fixed total |
|---|---:|---:|---:|---:|---:|---:|---:|
| t4p, private scanner and helpers | 1 | 17 | 2 | 20 | 8 | 31 | 59 |
| t4s, shared scanner | 3 | 18 | 2 | 23 | 7 | 31 | 61 |
| t5p, private optimizer with the new direct object | 1 | 17 | 2 | 20 | 8 | 31 | 59 |
| t5s, shared scanner and helpers | 4 | 17 | 2 | 23 | 7 | 31 | 61 |
| t6s, t5s objects relinked | 1 | 17 | 2 | 20 | 7 | 31 | 58 |

The two other executable faults are in `.wf_opt_agg` and `.wf_opt_promo_s`. The same 31 `.bss` fault addresses, including repeat faults, recur across the images. These include the kernel's access to `wf_opt_prebuf` at `15528000`.

[Per-child reconciliation](trace.tsv) gives **wait4 = fixed + high addresses + 2 pre-exec events + 1**. The pre-exec events belong to the child PID under the launcher name. Post-exec high addresses contribute 76–78 faults, including 0–2 with a kernel IP. High addresses are masked, so we cannot partition them further. In all 80 cases the child minor count exceeded the recorded child PID event count by one. That residual has no measured address. We leave it unassigned. It cancels in the comparison. With 77 high-address events, the three Trial 5 private, shared and relink counts are 139, 141 and 138. The independent [uninstrumented block](results.tsv) decides the medians.

### Why the shared build saves one read-only fault

Both Trial 5 arms take a header fault and a `.cc_ro` fault. The private optimizer touches six `.dormant_ro` windows, `450000` through `4a0000`. The shared optimizer touches five, `440000` through `480000`. The first three in each cover command-line strings and a vector constant in `wf_unit_c_includes`. Separate operand probes show the four later accesses **including those that do not fault**. Their effective addresses are the same at both pads.

| Access, in order | t5p address | First fault there | t5s address | First fault there |
|---|---|---|---|---|
| `wf_fs_read_phrase`, masked `vpermb` | `482300` | Yes | `46c340` | No, `strcmp` at `4605f8` covered it |
| `wf_inl_begin`, `wf_inl_fast` | `48ae90` | No, same window as the shuffle | `474df0` | Yes |
| `wf_sink_walk_body`, jump table | `493020` | Yes | `47d7f8` | No, same window as `wf_inl_fast` |
| `wf_ir_type_bytes`, byte table | `4a0e27` | Yes | `48b84f` | Yes |

That makes three new read-only faults in the private image and two in the shared one. [Private 1584](reads/t5p-1584.log) · [Shared 1584](reads/t5s-1584.log) · [Private 3696](reads/t5p-3696.log) · [Shared 3696](reads/t5s-3696.log). The shuffle mask was `0x3`. Neither the operand probes nor the function breakpoints contribute any fault count.

## Separating helper sharing from placement

**Trial 4 to Trial 5.** The private recompilation changes the direct object while keeping the private optimizer object. Its measured counts stay at 139. On [t4s at 1584](entries/t4s-1584.log) and [3696](entries/t4s-3696.log), predefinition uses the optimizer's helpers. After lexing begins, `wf_register_define_ex` (`6be040`, `6be880`) and `wf_unregister_define` (`6cf440`, `6cfc80`) first fault in two direct windows. In t5s, the optimizer now reaches both windows earlier and adds the `6a0000` fault.

At the same time `.text_opt` shrinks by 77,344 bytes at these pads. The t4s `7b0000` first fault at `wf_attach_nested_cold` (`7b0051`, `7b0891`) disappears. The corresponding t5s entries (`7ac701`, `7acf41`) lie in an already reached window. Other symbols also move. The optimizer total falls by one and the direct total rises by one. Keeping the same order **file** across a source change did not hold addresses fixed. The t5s minus t4s comparison measures the combined effect of the [helper patch](../directive-helpers-7187-2027-01-01/build/helpers.patch) and the resulting layout. A private-to-shared comparison also changes the scanner and its optimizer profile. Neither yields a pure cost per helper.

**Trial 5 to the relink.** The [change](build/order.patch) selects all eleven first entries observed in those three windows on both pads. Eight were first observed during predefinition and three later. They total 7,747 bytes of function bodies. One stable move places the group just before `wf_register_define_lazy`. This comparison holds the compiled objects and sharing fixed. It removes the three faults while retaining the read-only saving. It establishes that placement alone suffices here.

All [section and segment headers](build/audit.mk) match between t5s and t6s at each pad. The same 132 lexer definitions occur once and the [specialized direct object](../directive-helpers-7187-2027-01-01/checks/specialization.log) is reused, including 1,428 functions with 20,044 references to fixed front storage. The [link audit](build/checks.tsv) finds 204 changed text-symbol starts per placement, all inside `.text`. Beyond the eleven selected functions, 5–17 other starts and 7–18 other function spans change windows. The [crossing list](build/crossings.tsv) includes `wf_if_short` and `wf_warp_inactive_if`. Files using conditional directives and direct-mode files may behave differently.
