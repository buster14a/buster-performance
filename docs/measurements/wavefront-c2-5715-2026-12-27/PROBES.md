# Why these observations distinguish wrong output from a changed file

The [frozen plan](PLAN.md) gives the predicates. [observe.c](observe.c) is a new caller compiled
by clang. It uses the captured object directly. It does not read the baseline transcript,
checker verdict or a second execution to decide success. Clean comparison runs test the caller
and the arithmetic. [The replay guide](REPLAY.md) has the commands.

## Flow and values

- B1. The conditional's operands are `-1` and `1UL`. The usual arithmetic conversions yield
  unsigned long. On this target `r1(1)` must return 18446744073709551615.
- B2 and F1. The GNU range `1 ... 4` includes both 3 and 4. Both return 10. For F1,
  also count the pushes after `mov %rsp,%rbp` and the stack reservation in `cr_int`.
  Even a leaf has only 128 bytes of red zone below its stack pointer. An unconditional
  spill before dispatch, and its load to select the case, give an executed frame check.
  A correct C return alone cannot certify that access.
- B3 and B5. `value_type.h` exports the table of callers for static functions.
  Select exactly one row named `int_name switch`. Its switch controls on an assignment
  to an int, so 0, 129 and -127 select 1, 3 and 4. The supplied main passes 0x18281,
  0x100, 0x10000, -21381 and 5, all reaching the default arm in this row.
- B4. The supplied calls to `lt_changed` always use index zero. Index one is initialized
  to the second label. The code only writes slot zero, so a fresh `lt_changed(1,0)`
  returns 2.
- R3. `lt_early(3)` calls `lt_mixed(3,0)` and then `lt_mixed(0,1)`. The first selects
  the fourth table entry with x set to 9. The second takes the direct edge with x
  still 5. Their combination is 95.

## Calls and frames

- S1. The called function samples RSP as its very first action. The SysV AMD64 rule
  is RSP divisible by 16 immediately before this call, hence a remainder of 8 on entry
  after pushing the return address. The integer stub returns 7. The caller adds
  `3 * (3 & 7)` and must return 16. No callee prologue can hide a misaligned call.
- S2. Use an identity `sg_id` and record the actual RSP at each `sg_turn` entry.
  Four iterations contribute 2, 0 (goto), 4 and 5. Check every turn against the
  first, plus the count of calls and sum 11. Only differences of addresses are reported.
- F2. For `ra_stack_args` the seven integers 1 through 7 contribute 28. The struct
  contributes its first and last words, 10 and 40. The final scalar adds 8 and
  `buf[39]` adds 3. Check 89 along with a zero alignment remainder and a separate
  large return of `100 + 101 + 102 + 103 + 3 = 409`.
- F3. The element `wide[6]` holds 6. The array has requested alignment 64, so its
  address contributes zero to the early return. A conforming call to `sl_id` can use
  its own stack. This implementation writes 19 into 64 volatile local ints and
  returns its argument. It does not read or write any caller object.

## Relocations and symbols

- R1 and R2. `ia_check(0)` and `ia_check(1)` compare initialized pointers against
  `&ia_arr[4]` and `&ia_arr[2]`. For 4-byte ints the two addends are 16 and 8.
  The tests compare the addresses without dereferencing a suspect pointer.
- R4. Use GNU objdump to check the four displacement bytes of the RIP-relative
  operand. Move the data segment to 0x600000 in a second non-PIE link, still
  within signed 32-bit reach of the text near 0x401040 but outside signed 16-bit
  reach. Demand a clean link and `1,1` on the unmodified object, and the precise
  relocation diagnostic to establish a defect on a rejected link.
- Y1 and Y4. Use GNU readelf's symbol interval and section size. A symbol with
  positive size must fit its section. To check for a shortened function use objdump
  on the full address interval from the clean run, independent of symbol-based
  disassembly limits. The common `leave; ret` is reached by the tested case.
  `cc_second(2)` returns 9. `cc_places(0)` adds 30 twice, then computes
  `60 * 3 + 1 + 7 + 23 = 211`.
- Y2. `int ac_arr[10]` is a definition of 40 bytes. Check the symbol size against
  the declaration and against other compilers. A zero in the last element tests
  the storage, separately from the reported extent.
- Y3. A weak definition may coexist with a strong definition of the same name.
  Without the override, `ft_own_weak_called(3)` must return 7. With it the result
  must be 103. Require the precise duplicate-definition diagnostic on a rejected
  link. Also check the unresolved weak function and the independently supplied
  strong definition of `ft_weak`.

## Independent fixture review

Three read-only DeepSeek V4.1 Flash jobs ran one at a time on exports of
`26024aa7ff434c8013c06b9e750b89f694c0c2c9`. Each received the C2 text and gate,
checker and architecture references. Each could inspect at most three candidate
fixtures and derive answers, ABI or ELF requirements and gaps in their existing
callers. They submitted no patches and ran no builds or timing jobs.

| Job | Family | What was verified and used |
| --- | --- | --- |
| `261227-131758-a05b` | Branches and switches | Unused table slot, inclusive endpoint and default-only switch inputs. The exported table allows an external caller for the static function. |
| `261227-132434-d8b7` | Stack and frames | Stack argument order and sums for `request_align`. The separate `aligned_args` pairing suite is outside the primary roster. |
| `261227-132804-b3ed` | Relocations and symbols | Weak definition and missing override in `function_truth`. The proposed TLS example was set aside after inspection. `ta_p` is thread-local, but its pointee `ta_x` is ordinary data. |

The primary session selected the experiments, checked the source and object facts,
wrote the callers, reviewed each isolated edit, ran the gates and decided the classifications.
