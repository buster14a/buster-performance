# The whole compiler for strict 0C throughput (buster#4961)

**Version 8, 1 January 2027: NO-GO.** Both experiments have run on the 9700X. The chain of part 1 and the passes of part 2 cost what was planned ([RESULT-1.md](RESULT-1.md)), but an operator that leaves its kernel
for today's function costs 303 cycles on `sqlite3.c` and 246 on `raddbg_main.c` **(M)**, not about 70 ([RESULT-2.md](RESULT-2.md)). Both are above their kill numbers, 220 and 115.
With the measured numbers the total is **45.2 M cycles for `sqlite3.c`** (47.2 today, −4%) and **193.3 M for `raddbg_main.c`** (187.8 today, +3%).

Planned were 40.5 M and 175.1 M, 1.28 GB/s on `sqlite3.c`, not the goal of 2. Sections 1 to 6 still describe that plan; what was measured since stands beside it. Everything but the function bodies, 25.5 M cycles on `sqlite3.c`, stays as it is, and that alone is almost
what a compile at 2 GB/s may take in all (26 M).

The new lowering of the bodies exists as a counting program ([`count/`](count)). It runs on the recorded bodies of three programs and gives **the same micro-ops as today's compiler in 99.3% of the statements
that it claims to handle** on `sqlite3.c`, register for register (`lnk.c` 95.9%, `raddbg_main.c` 91.6%; the rest has known reasons). The instruction and misprediction
counts are real; the price of the new passes on the 9700X was carried over in two ways that agree (section 4), and RESULT-1 confirmed it within 0.7 M cycles. Names, scopes, jumps and local declarations are counted and checked in the same way.
Two programs that I had never looked at while writing the kernels give the same picture: SQLite's `shell.c` has the same micro-ops in 98.9% of those statements and the same jumps in all 248 functions compared, `radbin_main.c` 92.5% and 97.0%, and no use of a local is bound wrongly **(C)**.
The way back from an operator that no kernel knows is written since version 8. The second kernels of part 3 aren't.

**What earlier versions left out.** The stream pass took the marks of declarations, labels and lists in braces from a plain walk in the counting program that checks it, and nobody paid for that walk. Now a pass of its own finds them, 64 tokens at a time; the micro-ops are the same as before.
It is counted and in the budget: 0.9 M cycles on `sqlite3.c`, 3.2 M on `raddbg_main.c`. Two small inputs still come from the recording: which names are type names, and the type of each cast. They are a row of their own, assumed. Version 6 had already raised the price of all new passes on the 9700X, by 0.3 and 1.0 M.

Marks: **(M)** measured on the 9700X, with the document. **(C)** counted in this session on a Ryzen 9 7940HS (Zen 4) at `main` `9d4cb47a9`; counts, no times. **(A)** assumed.

## 1. The design in ten sentences

1. Mapping, lexing, naming, preprocessing and file-scope declarations stay today's code: they already work on lists and masks, and I found no change to them that the record doesn't already bound at about 1%.
2. Function bodies are no longer lowered one token after the other: whole functions, up to 6,144 tokens, form a chunk, and a longer function is cut behind a statement.
3. A names pass writes a 64-bit value for every operand that is a name or a constant; a function's locals, which a list pass over the declarations has found, are registered once when it starts, and 32 uses at a time then check that they lie in the block of their declaration.
4. A marks pass finds what declarations, labels and lists in braces drop and where they separate, 64 tokens at once: each region runs by a carry from its first token to its end. Then a stream pass drops the tokens that carry no operation (member names, the types of casts, doubled separators) and leaves one byte of class and one 16-bit index for each other token.
5. A round finds every operator whose operands are finished, wherever it stands in the chunk, writes its left value, its own token, its right value and the token behind it to a list, and compresses what it consumed out of the stream, so the operands of the next round are neighbours again.
6. After about 15 rounds the stream is empty and the list holds all operators, each behind its operands; nothing has searched for an operand or a matching bracket, and there was no stack and no recursion.
7. One counting pass over the token at which each operator ends gives its place in today's order of micro-ops, and the number of left operands that wait there gives today's register.
8. The list is split by kind, and a kernel for each kind computes 16 operators at once: types, forms, up to four micro-ops and the value of the result.
9. The jumps and labels of `if`, loops and `switch` come from lists of their heads; all rows are pressed together, and today's encoder reads them.
10. An operator that the kernels don't know is lowered by today's function for it, in its own row, because its operands are values by then; a statement with tokens that no round can read goes to today's walk.

Today's compiler decides at every token what comes next, and mispredicts 312,000 times in the bodies of `sqlite3.c` **(C)**. This one never asks that question: it decides once for a
list, and the chain from the stream to the last micro-op mispredicts 14,000 times **(C)**.

## 2. The data between the stages

The stages that stay keep their structures: source mapping, tiles of kind (u8), data (u32) and depths (u8), the name table, macro bodies, symbols, the encoder's output.
New is what a chunk of bodies needs. Sizes are `sqlite3.c`'s averages at 6,144 tokens **(C)**.

| structure | fields | size a chunk | access, and how long it lives |
| --- | --- | ---: | --- |
| tokens, as today | kind u8, data u32, depth u8 | 36 KB | in order; a chunk |
| `val[]` | today's `WfVal`, 64 bits: register or place, type word, displacement. One for each name or constant, in order; an operator writes its result where its left operand was | 13 KB (1,640 values) | **by index**; a chunk |
| stream | class u8 and index u16, two copies | 2 × 18 KB; a round leaves about two thirds of it | in order; a round |
| handles | class u8, flag u8, and u16 each: left value, operator's token, right value, token behind | 25 KB (2,460 handles) | in order; a chunk |
| places | u16 a token: 12 bits row, 4 bits waiting left operands | 12 KB | **by token**, then one prefix sum; a chunk |
| contexts | u16 a token: how many left operands wait outside this call or index; u8: the register of the last operator that ends here | 18 KB | **by token**; a chunk |
| locals | u16 each: first and last token of the block, slot, earlier declaration of the same name; u64: the value | 1.5 KB (95 names) | **by number**, as tables in registers; a chunk |
| lists by kind | 16 bytes a handle: u16 each for left value, right value, operator's token, token behind, row, class, two registers | 39 KB | written by position, read in order; a chunk |
| rows | four micro-ops of u64 | 80 KB | written by row, read once in order |
| micro-ops, as today | u64 | 17 KB (2,070) | until the encoder has them |

Only `val[]`, the places and the contexts are read by index in memory, and they fit the 48 KB of L1D. The rest streams through L2.

## 3. The hot loops

### What stays

| stage | its loop today | hot code **(C)** |
| --- | --- | ---: |
| lexer | `wf_lex_tile_core`, `wf_parse_ints_batch`: 64 bytes a turn | 11 KB |
| names | `wf_intern_batch_t1s_4w`, `wf_intern_block_scan`: four sets at once | 9 KB |
| directives | `wf_handle_directive`, `wf_warp_inactive_if`, `wf_define_streak_batch` | 39 KB |
| macro expansion | `wf_pp_expand_raw_to_tile`: 64 tokens a turn, a macro of one token in place | 56 KB |
| declarations | `wf_fs_phrase_run`, `wf_structure_tile`, `wf_init_*` | 135 KB |
| encoder and object | `wf_encode_flush`, 16 micro-ops a turn; `wf_build_elf` | 13 KB |

Hot code is the size of the functions that hold 90% of the stage's instructions on `sqlite3.c`. For the bodies that are 40 functions with 83 KB today.

### Names and scopes (`count/ctl.h`, `pn_names` and `pn_places`)

```c
for (f = 0; f < functions; f++) { bind_locals(f); for (; i < end[f]; i++) v[i] = table_of_kind[kind[t[i]]][data[t[i]]]; }        // scalar: one load a value
for (i = 0; i < values; i += 32)
{
    zmm x = local_number(v + i), at = loadu(t + i);  mask32 loc = is_local(v + i);                                                // number 0: what the name means outside
    mask32 out = loc & (cmplt_epu16(at, look(FIRST, x)) | cmpgt_epu16(at, look(LAST, x)));                                        // look: four permutex2var_epi16, 128 entries
    list(compress_epi16(out, i), compress_epi16(out, at), compress_epi16(out, x));  put_slot(v + i, loc, look(SLOT, x));
}
while (left) /* 32 at a time */ x = look(EARLIER, x), check again;                                                                // 2,358 of 53,273 uses on sqlite3.c come here
```

All uses of locals in the three programs find the declaration that today's compiler gives them **(C)**. The same tables read with gathers cost three times the cycles.

### A round (`count/stream4.h`, `p2_round`)

`c0`, `cm1`, `cp1`, `cp2` are the class bytes at, before and behind each place, `I` the 16-bit indexes. Tables have 64 bytes and stay in registers.

```c
for (uint32_t b = 0; b < n; b += 61)                                            // three places reach into the next window
{
    mask64 kl = cmpge_epu8(permutexvar_epi8(cm2, T_RIGHT), permutexvar_epi8(c0, T_LEFT));   // the left value belongs to the operator before it
    mask64 kr = cmpge_epu8(permutexvar_epi8(c0, T_RIGHT), permutexvar_epi8(cp2, T_LEFT));   // the right value belongs to this one
    zmm pm = permutexvar_epi8(cm1, T_BEFORE);
    zmm r = ternarylogic(pm, permutexvar_epi8(c0, T_AT), permutexvar_epi8(cp1, T_BEHIND), 0x80);
    r = ternarylogic(r, permutexvar_epi8(cp2, T_SECOND), mask_mov_epi8(NO_BINARY_OR_PREFIX, kr, ONES), 0x80);
    r = and(r, mask_mov_epi8(ONES, kl, NO_BINARY));                             // one bit a pattern: binary, prefix, postfix, ( v ), [ v ], ? :, statement
    u64 v = cmpeq(c0, VALUE), run = v | cmpeq(c0, COMMA), s0 = (cmpeq(c0, CALL) << 1) & v;  // calls whose arguments are all values:
    u64 end = (run + s0) & ~run, ok = pdep(pext(rparen, end), s0);              // a carry runs over the arguments to the closing parenthesis
    u64 h = handles(r, ok, end), gone = at(r) | behind(r) << 1 | second(r) << 2 | args(ok, end) | carry;
    storeu(C2 + o, maskz_compress_epi8(~gone, c0));                             // what stays, side by side
    storeu(I2 + o, maskz_compress_epi16(~gone, i0)); ...                        // both halves
    zmm at = maskz_compress_epi8(h, IOTA), p = cvtepu8_epi16(at);                   // about ten handles a window: compress their places once, then look up
    storeu(H.kind + m, permutexvar_epi8(at, c0));
    storeu(H.left + m, permutex2var_epi16(im1_lo, p, im1_hi)); ...                  // operator, right value, token behind: p + 1, p + 2, p + 3
    o += popcnt(~gone); m += popcnt(h);
}
```

About 175 instructions for 61 places, 1.8 KB of code; the rounds together read 2.4 places a body token.

### Places and registers (`count/pipe4.c`, `p3_ranks`)

```c
for (i = 0; i < m; i++) { c = place[behind[i]]; rank[i] = c; place[behind[i]] = c + rows_of_kind[i]; }   // scalar: several may end at one token
for (b = 0; b < tokens; b += 32) place[b..] = prefix_sum_epi16(place[b..] + (operator_starts_waiting(b) << 12), &carry);
for (j = calls_and_indexes; j-- > 0;) mask_storeu_epi16(context + open + 1, bzhi(~0, length), set1_epi16(waiting_at(open)));   // inner ones last
row = (place_before[behind] & 0xfff) + (rank & 0xfff);                                                    // 32 at a time
reg = shuffle_epi8(OWN_REGISTERS, waiting[operator] - context[operator]);                                 // r8 r9 r10 rsi rdi rdx rcx rax; 64 at a time
reg = mask_mov_epi8(reg, nothing_waits & ends_context, last_register[behind]);                            
```

### Split by kind (`count/pipe4.c`, `p4_split`)

```c
zmm kind = permutexvar_epi8(class, KIND), pos = 0;                                                         // 64 handles a turn
for (k = 0; k < 12; k++) { mask[k] = cmpeq(kind, k); pos = mask_expand_epi8(pos, mask[k], IOTA); }          // a handle's number among its kind in this turn
to = add_epi32(permutexvar_epi32(kind, list_end), slli_epi32(pos, 4)); list_end += popcnt_epi64(mask) * 16;
records = transpose_8x8_epi16(left, right, operator, behind, row, class, own, target);                      // 16 bytes a handle
for (i = 0; i < 64; i++) store128(lists + to[i], records[i]);                                               // three instructions a handle
```

390 instructions for 64 handles, 4.0 KB. The first version compressed every column for every kind, 103 compresses for 64 handles, and took 4.1 cycles a body token here; this one takes 1.7 and gives the same micro-ops **(C)**.

### A kernel (`count/k3.h`, `k_binary3`)

```c
for (i = 0; i < n; i += 16)
{
    left, right, reg, row = columns_of(load4x512(list + i));                    // 8 permutes: 16 records to columns
    V2 l = fetch16(val, left), r = fetch16(val, right);                         // 16 loads with inserts, then type words and displacements apart
    zmm fl = form_index(l.lo), fr = form_index(r.lo);                           // size, sign and place in six bits
    mask16 ok = testn(illegal_forms(l, r)) & testn(crossing_types(fl, fr)) & right_register_differs;
    zmm ty = ternarylogic(promoted(fl), promoted(fr), is_comparison, ...), op = permutexvar_epi8(OPS, operator | form(r));
    row0 = load_left(l, reg), row1 = op(reg, r), row2 = setcc(unless a condition takes the flags);
    store4x4(rows + row, row0, row1, row2, 0); scatter16(val, left, result(reg, ty)); escape[i >> 4] = ~ok;
}
```

About 250 instructions for 16 operators, 3.0 KB. The other ten kernels have the same form and 1.4 to 3.3 KB each.

### What shares the L1I

The passes of a chunk run one after the other: 54 KB for part 1's chain, 8 for the marks, 2.4 for names and scopes, 7.0 for jumps and 6.5 for local declarations **(C)**, and each loop has 0.5 to 9 KB. So each chunk brings the code in from L2 once: 860 lines for 6,144 tokens from the chain. That
is in the budget at 8 cycles a line **(A)**, 0.6 M cycles on `sqlite3.c`; the other 380 lines (0.3 M) are covered, because those passes are priced at or above 0.55 of their cycles here, fetches included. Today 83 KB of body code compete for the 32 KiB at every token.

## 4. The budget

Each cell: instructions a token / mispredictions a token / waits in M cycles: **M cycles on the 9700X**. `sqlite3.c` has 671,739 tokens (542,731 of them in bodies), `raddbg_main.c`
about 2.95 M (1,444,775).

| stage | `sqlite3.c` today | design | `raddbg_main.c` today | design |
| --- | ---: | ---: | ---: | ---: |
| kernel | **3.3** (M) | **3.2** (M, floor A) | **22.1** (M) | **20.6** (M, floor A) |
| lexer | 12.4 / 0.055 / 0.9: **3.7** | **3.7** | 16.6 / 0.028 / 3.8: **15.8** | **15.8** |
| names | 13.4 / 0.023 / 1.4: **3.6** | **3.6** | 17.8 / 0.025 / 5.7: **18.1** | **18.1** |
| directives | 20.1 / 0.098 / 0.5: **5.2** | **5.2** | 12.4 / 0.051 / 1.6: **13.5** | **13.5** |
| macro expansion | 13.2 / 0.063 / 0.5: **3.6** | **3.6** | 17.6 / 0.040 / 1.4: **15.2** | **15.2** |
| declarations | 19.4 / 0.067 / −0.4: **3.6** | **3.6** | 34.7 / 0.050 / 0.4: **24.7** | **23.1** (A, part 3) |
| **bodies** | 64.4 / 0.437 / 1.0: **21.6** (M) | **15.0** | 50.4 / 0.184 / 8.6: **66.3** (M) | **56.7** |
| – type names, types of casts (part 1), not built | | 1.4 / 0.003 / 0: 0.2 (A) | | 0.7 / 0.001 / 0: 0.5 (A) |
| – marks of declarations, labels, lists (part 1) | | 5.4 (C) / 0.008 (C) / 0: 0.9 | | 3.9 (C) / 0.008 (C) / 0: 3.2 |
| – rounds and kernels (part 1) | | 33.2 (C) / 0.020 (C) / 0.6 (A): 7.5 | | 20.0 (C) / 0.011 (C) / 1.7 (A): 20.2 |
| – names, scopes, slots (part 1) | | 2.4 (C) / 0.008 (C) / 0: 0.6 | | 1.6 (C) / 0.002 (C) / 0: 1.5 |
| – jumps and labels (part 2) | | 7.3 (C) / 0.004 (C) / 0: 1.1 | | 2.6 (C) / 0.003 (C) / 0: 1.9 |
| – local declarations (part 2) | | 4.4 (C) / 0.003 (C) / 0: 0.8 | | 3.5 (C) / 0.002 (C) / 0: 2.5 |
| – second kernels (part 3) | | 0.3 / 0.003 / 0: 0.1 (A) | | 0.9 / 0.002 / 0: 1.0 (A) |
| – operators by today's functions | | 4.5 / 0.024 / 0: 1.2 (A); **measured: 17.5 / 0.127: 5.5 (M)**, without part 3 | | 10.1 / 0.033 / 0: 9.3 (A); **measured: 56.5 / 0.229: 32.4 (M)**, without part 3 |
| – starts and ends of functions, returns of structures, frames: as today | | 3.3 (C) / 0.013 (C) / 0.3: 1.0 | | 4.0 (C) / 0.011 (C) / 3.7: 7.1 |
| – counted as bodies by the replay, elsewhere by me | in 21.6 | 1.6 | in 66.3 | 9.4 |
| encoder and object | 8.8 / 0.009 / 0.4: **1.7** | **1.7** | 5.3 / 0.002 / 1.3: **4.5** | **4.5** |
| rest | 2.9 / 0.017 / 0.2: **0.9** | **0.9** | 8.8 / 0.019 / 0.8: **7.6** | **7.6** |
| **sum** | **47.2** | **40.5** | **187.8** | **175.1** |
| **sum with what was measured, without part 3** | | **45.2** | | **193.3** |

Rows are rounded; [`count/budget.py`](count/budget.py) has the arithmetic. In the measured rows, instructions and mispredictions are for each body token, in the others for each token of the file. The last row also takes RESULT-1's times for parts 1 and 2
(+0.7 and −0.6 M) and drops today's functions for elements of lists in bodies (0.2 and 4.9 M), which the measured number contains; without that credit it is 45.4 and 198.1.

- Today's instructions and mispredictions are my profile by function **(C)**, put into stages and brought to the 9700X with the ratio of the totals there and here (0.989 and 0.94). Cycles of
  the kernel and the bodies are measured (`replay/RESULTS.md` and the record's profiles); the other rows follow the record's profile by function. "Waits" is what remains of a row after
  0.19 cycles an instruction and 33 a misprediction (37 in bodies), so it also holds the error of those prices: that is why declarations show −0.4.
- **The price of the new passes**, and most depends on it. I can count their cycles only here, on Zen 4, which does each 512-bit operation in two halves. Two ways to carry them over agree: a cycle here counts as **0.58** on the 9700X, mispredictions apart.
  - *By today's own AVX-512 functions.* Seven of them (lexer, encoder, name table, newlines, skipped text, declarations) cost 0.307 cycles an instruction on the 9700X (the record's cycles by function **(M)** over my instruction counts **(C)**) and 0.532 here **(C)**.
    Up to version 5 I used 0.55, because the mean included an eighth function that waits for the name table's memory here, at 1.4 cycles an instruction. The new passes have no such waits.
  - *By limits and waits.* [`count/limits/`](count/limits) steps through every eighth chunk, takes each instruction's cost on both CPUs from uops.info, and adds up, loop by loop, what dispatch, pipes, loads and stores need at least: 9.6 cycles a body token on Zen 4 and 6.4 on Zen 5 **(C)**.
    That is a ratio of only 0.66, since half of the chain's instructions are scalar and only 30% touch a 512-bit register. The other half of the cycles here is waiting: latencies, short loops, code from L2. In today's seven functions the 9700X waits between 0.12 and 0.67 times as long as Zen 4.
    With each function's share in turn the chain comes to 0.39 to 0.67, with 0.57 in the middle. The lexer's core, which has nearly the same mix of instructions as the chain, also gives 0.57.

  The chain needs 20.1 and 20.6 cycles a body token here **(C)**, medians of five runs, which makes 12.4 and 12.6 there; the marks need 2.4 and 3.0 here and 1.7 and 2.2 there. That is 0.28 an instruction; M1's eight-wide pass C2 had 0.287 on the 9700X **(M)** (`wavefront-4961-ceiling-2026-12-21`).
  With a ratio of 0.50 the sums are 39.4 and 172.0 M, with 0.64 they are 41.3 and 177.4 M. At Zen 4's own price they are 46.1 and 191.1 M, so `raddbg_main.c` would be slower than today.
- **Shares.** Of the 40.5 M on `sqlite3.c`, 27.1 M are work that stays as it was measured, 11.0 M are counted here and priced as above, and 2.4 M are assumed. Of
  `raddbg_main.c`'s 175.1 M: 127.8, 34.4 and 12.9. Three quarters of what is assumed there are operators that leave: 9.3 M, from the totals of today's functions for them. Measured, they are 32.4 M: mispredictions, setting up operands and calls, and cold code cost as much again as the functions themselves (RESULT-2).

**What holds the sum up.** The bodies aren't what keeps it from falling further. The stages before them (lexer, names, directives, expansion, declarations) take 19.7 M on `sqlite3.c`, the kernel 3.2,
encoder, object and rest 2.6: 25.5 M without a single body token, where 2 GB/s allows 26 M for everything. The preprocessor in the wide sense (names, directives, expansion) is the largest block with 12.4 M.

**What I looked at there and left alone.** None of it is a part, because nothing promised more than about 1%:

- Skipped text (3.1 M instructions for 3.6 MB): the scan already looks for `#` first and settles comments only where one matters. The record has its levels without branches at ±0.15%.
- Macros of one token: replaced in place already; eight at once with gathers saved a third of the mispredictions and cost as much.
- `#define` lines: runs of them have a path of their own; letting them wait cost 2.3 to 3.8% in large units.
- Tables at file scope: `raddbg_main.c` has 1.4 M tokens of them in 38,700 rows **(C)**, most of them Zydis's, and today's functions for initializers need 60 M instructions there, 13 M cycles. But they are tuned for these shapes of rows already: the largest takes about
  17 instructions a token. Kernels that read a column of 16 rows at once might save 1.5 M **(A)**, on this program only. `sqlite3.c` has 12,000 elements in all.
- The kernel: page faults fell from 470 to 158 on `sqlite3.c` and from 1,293 to 893 on `raddbg_main.c` since 21 December **(C)**. What is left to the measured floor without state outside the process (floor A,
  `wavefront-5673-kernel-floor-2026-12-21`) is 0.1 and 1.5 M cycles: memory of the largest tier packed into huge pages. It is in the sum.

## 5. Full C17 and the GNU extensions

Nothing is refused by a list of known exceptions. Two checks let only known things through, and everything else goes to code that exists today.

| what leaves the fast path | how it is noticed | how often: `sqlite3.c` / `lnk.c` / `raddbg_main.c` **(C)** | cost |
| --- | --- | --- | --- |
| an operator with a form that its kernel doesn't know: structures by value, bit-fields, floating point, `/ %`, `_Atomic`, `__int128`, mixed widths, indirect calls, casts of constants | each kernel tests the type words against the forms it knows and sets a bit for each operator; a value without a type (0) always sets it | 18,200 / 44,700 / 131,700 operators: 0.033 / 0.093 / 0.091 a body token | today's function for the operator: planned 200 instructions and 1.1 mispredictions **(A)**; measured 520 and 3.8 on `sqlite3.c`, 620 and 2.5 on `raddbg_main.c` **(M)** |
| a declaration with a structure's body, a function pointer, `typedef`, an attribute or `typeof` | a mask of rare tokens in the marks pass | 126 / 215 / 423 statements | the plain walk finds the marks of that statement; in the row of the marks |
| tokens that no round reduces: statement expressions, `asm`, `_Generic`, `va_arg`, builtins that take types, more than 30 arguments | the stream isn't empty when two rounds change nothing | 0.06% / 0.20% / 0.20% of the tokens | today's walk for the statement |
| `goto`, labels, `switch`, `case` | classes of their own; lists of heads | in the control pass | none extra |
| a local declaration that isn't a plain name with a known type: arrays, function pointers, brace initializers, `static`, `_Alignas` | its first eight tokens don't match the form, or its type has no entry | 120 of 7,917 / 826 of 8,023 / 1,667 of 14,003 locals | today's function for the declaration, about 440 instructions |
| variable-length arrays, nested functions, computed `goto` | the declaration pass and the label classes know them | not seen in the three programs | today's walk for the function |
| an error in the source | a value without a type, or tokens left over | – | today's walk for the function, so every diagnostic and their order stay |

- **Order of evaluation.** The rows stand in today's order, so side effects, `volatile` accesses and sequence points are where today's compiler puts them. `&&`, `||` and `?:` jump at their operator's token.
- **Typedef names.** `(T)(x)` and `T * x` depend on what a name means at that place. The names pass runs before the stream and marks type names, block scope included. The counting program takes these marks from the recording, and the types of casts too: 141,652 names and 9,257 types in parentheses on `sqlite3.c`, 401,959 and 17,170 on `raddbg_main.c` **(C)**, in the budget at 3 and 60 instructions each **(A)**. The recording lacks the block-scope ones: 6 wrong operators of 208,531 on `sqlite3.c`.
- **Operands that aren't evaluated.** `sizeof`, `_Alignof`, `typeof` and the unchosen parts of `_Generic` are resolved by the names pass and reach the stream as one constant.
- **Jumps and labels** are the same as today's in 99.6%, 98.5% and 86.5% of the functions that could be compared **(C)**; the rest are statement expressions, which leave. The step of a `for` stands behind its body, so the press
  copies rows by segments there.
- **Registers and frame slots of locals** are today's in 99.5%, 98.9% and 98.7% of the locals that the list pass handles, and their types in all but 3 of 27,330 **(C)**; with the functions that are longer than a chunk it is 99.5%, 96.5% and 96.8%. The slots of a call's waiting arguments aren't built: a prefix sum over the calls' masks, a few
  instructions for 32 rows **(A)**.

## 6. The parts on which the saving rests

Largest first. "Without it" is the whole's sum when that part fails.

| part | saves, `sqlite3.c` / `raddbg_main.c` | cheapest experiment that could refute it | kill | without it |
| --- | ---: | --- | --- | ---: |
| [1. Bodies by rounds and column kernels](part-1.md) | −5.6 / −7.4 | run the counting program that exists on the 9700X: the first pass over each recording in a fresh process | more than 20 cycles a body token from the marks to the pressed micro-ops on `sqlite3.c` (15.2 budgeted) | 46.2 / 185.7 |
| [2. Jumps and local declarations by lists](part-2.md) | −0.9 / −0.6 | run `count/decl` and `count/pipe4` on the 9700X: both passes exist and give today's results | more than 5 cycles a body token for both together on `sqlite3.c` (3.5 budgeted, 5.2 today) | 41.4 / 175.6 |
| [3. Second kernels: structures by value, initializer elements, constants](part-3.md) | −0.1 / −3.2 | count today's functions for those operators on the 9700X, by class | less than 45 cycles an operator on `raddbg_main.c` | 40.6 / 178.3 |

**Results.** Part 1's first experiment passed (16.0 cycles) and its second failed (303 and 246 cycles an operator that leaves, limits 220 and 115). Part 2 passed (3.9 cycles). Part 3 wasn't tried: if kernels took every binary operator, assignment, prefix operator, `?:` and element of a list at no cost, `raddbg_main.c` would still need 16.7 M cycles for the rest, above its limit of 15.15. They would have to take most of the calls with structures too.

Part 3 needs part 1. Part 2 works with today's walk too. With part 1 alone the sums are 41.6 and 180.4 M.

**Why this isn't one of the designs that lost.**

- *M1* (12 December; 195 to 203 instructions a body token against 71 to 81). Its parser walked token by token with a state for each function, and its typed pass took one record of each of eight
  unrelated functions, fetched ten operands apart for each and computed every alternative: 740 instructions for eight records. Here a list holds one kind, operands are neighbours, and the same
  work is 47.2 instructions a token, counted, with today's micro-ops as the check.
- *Designs A and E'* (21 December; 184 a token). Their kernels are scalar loops over one node at a time, and 60% of their mispredictions are in serial passes for links, attributes and control.
  The record's bound says that an ideal data-parallel evaluator gives 1.03 times overall, because it only replaces 8.6 M cycles of evaluation by 7.3 M. This design replaces more than the evaluation:
  recognizing the statement, parsing, calls, conditions and returns, in all 30.3 M of the bodies' 43.7 M instructions and 250,000 of their 312,000 mispredictions **(C)**.
- *The flat lowerer, statement memos, multi-token idioms, threaded handlers* kept one decision a token or a statement and made the chain before it longer. Here no branch waits for a token.
- *Order by shape (#5132) and SIMT over functions (#5260)* had to bring the results back in order. Here the place is known before the kernel runs.

## 7. Steps with identical objects

**Stopped before step 2.** The second experiment took the place of step 4 and refuted its −6 M. These were the steps:

1. **Before any compiler code: run `count/pipe4` on the 9700X** with the recordings of the three programs. It needs no change to the compiler and decides part 1 in an hour.
2. **Names first.** Split names from today's walk: a pass writes `val[]` for a function, and the walk reads it. Identical objects; it should be level within 1%.
3. **The chain beside the walk.** A chunk goes through the chain; a statement with an operator that leaves goes to today's walk. 56% of `sqlite3.c`'s body tokens are in statements without one **(C)**, so this step is
   about level in time, but every object must be identical, and the walk stays as the check.
4. **The fallback by operator.** Today's functions for single operators get rows to write to. From here the walk isn't called for ordinary statements. **This was to be the step that pays first, about −6 M on `sqlite3.c`.** Measured, it is about −2 M there and a loss on `raddbg_main.c`.
5. **Jumps and locals in bulk (part 2)**, then **one second kernel after the other (part 3)**, each with its own count of what it takes.
6. Delete the walk's expression code, about 60 KB of hot code.

Each step compares objects over the whole corpus of `wf_gates`, and the chain keeps a mode that runs both and compares micro-ops, as the counting program does.

RESULT: {"title": "Function bodies by reduction rounds and column kernels, the rest as today", "verdict": "NO-GO", "sqlite3_mcycles": -2.0, "raddbg_mcycles": 5.5, "confidence": 0.8, "kill": "hit: an operator that leaves costs 303 cycles on sqlite3.c (limit 220) and 246 on raddbg_main.c (limit 115), handover included"}
