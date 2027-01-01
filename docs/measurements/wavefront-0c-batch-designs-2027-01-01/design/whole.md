# The whole compiler for strict 0C throughput (buster#4961)

**Version 1, 1 January 2027: a first version, kept here so that nothing is lost.** The parse of the bodies is built as a counting program and counted on
real input. Every other number of the new body lowering is an estimate. The other stages stay as they are in this version.

Marks: **(M)** measured, with the document. **(C)** counted in this session on a Ryzen 9 7940HS (Zen 4), where `main` at `9d4cb47a9` needs 105.1 M
instructions and 549.6 K mispredictions on `sqlite3.c`, and 488.0 M and 1,248.5 K on `raddbg_main.c`. Counts only, no times. **(A)** assumed.

## 1. The design in ten sentences

1. The source is mapped, lexed in windows of 64 bytes into tiles, and preprocessed and named as today.
2. File-scope declarations are read as today.
3. Function bodies are no longer lowered one token at a time. Several bodies, up to 4,096 tokens, form a chunk whose working set stays in L1 and the near half of L2.
4. A name pass walks the chunk's declarations and blocks in order and gives every leaf a 64-bit value.
5. A stream pass drops what carries no operation: member names, the types and parentheses of casts, doubled separators. What stays is a byte of class and a 16-bit index a token.
6. A round finds every operator whose operands are both values, all at once, with eight table lookups and two compares a window, writes them to a list and compresses what they consumed out of the stream.
7. So the operands of the next round are neighbours again, and no pass has to search for an operand, a matching bracket, a depth or a height.
8. After at most some twenty rounds a chunk is empty, and everything in one round of one kind can be computed side by side, 16 to a vector: types, forms, registers and micro-ops.
9. A micro-op's place follows from the token at which today's walk would have emitted it and the round, so one counting pass puts them in today's order, and the encoder is today's.
10. A statement with a construct that the kernels don't know goes to today's walk. Today's compiler decides what to do next at every token and mispredicts at more than half of them; this one decides once a list.

## 2. The data between the stages

| structure | fields | size for a chunk of 4,096 tokens | where, and how long |
| --- | --- | ---: | --- |
| tile, as today | kind u8, data u32, depths u8 | 24 KB | L1/L2, a tile |
| `val[]` | the 64-bit value of today's `WfVal`: register, place, type word, displacement | 32 KB | L1/L2, a chunk |
| stream | class u8 and token index u16, two copies | 2 × 12 KB, shrinking by a third a round | L1, a round |
| handles | kind u8, and the indexes of the left value, the operator, the right value and the token behind, u16 each | 9 bytes each, 0.39 a token **(C)** | L1, a chunk |
| slots | waiting left operands at each token, u8 | 4 KB | L1, a chunk |
| staged micro-ops | three columns of u64 a handle, and a count u8 | 25 bytes a handle | L1/L2, a chunk |
| micro-ops | today's u64 | 18 KB | L1/L2, until the encoder has them |

## 3. The hot loop of a round

```c
// c0, cm2, cm1, cp1, cp2: the class bytes at, before and behind each of 64 tokens. T_*: tables of 64 bytes, one register each.
mask64 kl = cmpge_epu8(permute(cm2, T_RIGHT), permute(c0, T_LEFT));   // the left value belongs to another operator
mask64 kr = cmpge_epu8(permute(c0, T_RIGHT), permute(cp2, T_LEFT));   // the right value belongs to this one
zmm r = permute(cm1, T_BEFORE) & permute(c0, T_AT) & permute(cp1, T_BEHIND) & permute(cp2, T_SECOND);
r = clear(r, kl, BINARY); r = clear(r, ~kr, BINARY | PREFIX);         // one bit a pattern: binary, prefix, member, ( v ), [ v ], ?:, statement
uint64_t values = v | comma, s = (call_paren << 1) & v;               // calls whose arguments are all values
uint64_t end = (values + s) & ~values, good = pdep(pext(rp, end), s), args = (end & rp) - good;
uint64_t gone = at(r) | behind(r) << 1 | second(r) << 2 | args | (good >> 1) | (end & rp);
store(C2 + o, compress_epi8(~gone, c0)); store(I2 + o, compress_epi16(~gone, index)); o += popcnt(~gone);
store(list + n, compress(handles, r, I[-1], I[0], I[1], I[2])); n += popcnt(handles);
```

The stream pass and a round are about 1.5 KB of code each **(C)**.

## 4. The budget

M instructions, K mispredictions and M cycles. Today's instructions and mispredictions are this session's profile by function, put into stages and scaled to the 9700X's
totals (104 M and 517 K); cycles are 0.19 an instruction and 33 a misprediction plus waits, and the bodies are the replay's (**(M)** `replay/RESULTS.md`).

| stage | sqlite3.c today | design | raddbg_main.c today | design |
| --- | ---: | ---: | ---: | ---: |
| kernel | 3.3 **(M)** | 3.3 | 22.1 **(M)** | 22.1 |
| lexer | 8.4 M, 37 K: 3.7 | 3.7 | 48.7 M, 83 K: 15.8 | 15.8 |
| names | 9.0 M, 16 K: 3.6 | 3.6 | 52.3 M, 73 K: 18.1 | 18.1 |
| directives | 13.5 M, 66 K: 5.2 | 5.2 | 36.5 M, 150 K: 13.5 | 13.5 |
| macro expansion | 8.9 M, 43 K: 3.6 | 3.6 | 51.8 M, 119 K: 15.2 | 15.2 |
| declarations | 13.1 M, 45 K: 3.6 | 3.6 | 102 M, 147 K: 24.7 | 24.7 |
| bodies | 43.3 M, 293 K: 21.6 **(M)** | 20 M, 75 K: 8.5 **(A)** | 148 M, 545 K: 66.3 **(M)** | 64 M, 190 K: 26 **(A)** |
| encoder and object | 5.9 M, 6 K: 1.7 | 1.7 | 15.5 M, 7 K: 4.5 | 4.5 |
| rest | 2.0 M, 11 K: 0.9 | 0.9 | 25.8 M, 56 K: 7.6 | 7.6 |
| **sum** | **47.2** | **34.1** | **187.8** | **147.5** |

The bodies' row: 542,731 body tokens on `sqlite3.c`. Stream and rounds 9.6 instructions and 0.0024 mispredictions a token **(C)**; names, declarations, control,
kernels and order about 24 more **(A)**; 8% of the tokens by today's walk on `sqlite3.c`, 15% on `raddbg_main.c` **(A)**.

## 5. Full C17 and the GNU extensions

A token of a class that the patterns don't know stops its statement: what a round can't reduce is left over at the end, so nothing unknown passes unseen. Left over on
`sqlite3.c`: 0.6% of the tokens, mostly array initializers and builtins; on `lnk.c` 6.7% and on `raddbg_main.c` 8.2%, mostly compound literals and designated
initializers **(C)**. Those statements go to today's walk, which also gives every diagnostic. What the kernels themselves refuse isn't counted yet.

## 6. The part on which the saving rests

**Bodies by reduction rounds.** It is all of the saving in this version. The parse is counted. The kernels aren't: the cheapest experiment that could refute them is
one binary kernel, one member kernel and the placing of their micro-ops on recorded values, counted in instructions a handle. More than 45 instructions a body token in
all, or more than a quarter of the tokens for today's walk, kills it. Without it the whole stays where it is.

Designs A, E' and M1 tried passes over bodies and lost. Design A's kernels are scalar loops over one node at a time and read six to eight columns of a 700 KB batch
(`wavefront-4961-ceiling-2026-12-21/design-a/c_wavefront_batch.c`, `wfb_k_alu`). M1's parser walked token by token, a state machine for each function, and its typed pass
fetched ten operands of eight unrelated functions with separate loads and computed every alternative for each
(`wf_kernels.c` at buster `fc0c4bf7`, `wfk_c3_t8_run`): 740 instructions for eight records. Here a list has one kind, and the parse that finds the operands costs 9.6
instructions a token, where the parse of 21 December needed 25.8.

## 7. Steps

To be worked out.

RESULT: {"title": "Bodies by reduction rounds over L1-resident chunks", "sqlite3_mcycles": -13.1, "raddbg_mcycles": -40.3, "confidence": 0.2, "kill": "count the binary and member kernels and the placing of their micro-ops on recorded values: above 45 instructions a body token in all, or above 25% of the tokens left to today's walk"}
