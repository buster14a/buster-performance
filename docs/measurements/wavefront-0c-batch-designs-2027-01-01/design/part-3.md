# Part 3: second kernels for structures by value, initializer elements, constants and `?:`

Saves **3.2 M cycles on `raddbg_main.c`** (1.7%) and **0.1 M on `sqlite3.c`**, predicted. It needs [part 1](part-1.md). Nothing of it is built: what today's functions cost is counted, what the new kernels
cost is assumed from the eleven that exist. Marks as in [`whole.md`](whole.md): **(M)** measured on the 9700X, **(C)** counted on Zen 4, **(A)** assumed.

## 1. The mechanism

1. Part 1 leaves 131,700 operators of `raddbg_main.c` to today's functions, and 87,400 of them belong to four groups **(C)**: structures by value (37,700), elements of initializers (27,300), constants (15,400) and `?:` (7,000).
2. Each group gets a list and a kernel like the existing ones; a structure first becomes one entry for every 8 bytes, by a prefix sum over the sizes, and then all entries are the same two micro-ops.
3. An initializer's element gets its place from the number of commas before it in its braces, one level of braces at a time, where today a cursor walks over the type's members.
4. Operators with two constants are computed 8 at a time in 64 bits and cut to their type's width; `sizeof` is a table look-up that the names pass does.
5. What this removes: the chain of questions in `wf_emit_call_full_cold`, `wf_init_store_local`, `wf_eval_sizeof_size_cold` and their like, 201 instructions and 0.59 mispredictions an operator **(C)**.

## 2. Data and hot loops

The lists are part 1's handles. New are two tables that the declarations fill once: size, alignment and passing class by structure number, and a row (offset, type) for every member. Both exist today as structures of
several fields; the kernels need them as columns. 10 KB of code for four kernels **(A)**, each run once a round that has work.

**Structures by value.** Up to 64 bytes today's compiler copies by words through r11, above that it writes `rep movsb`. The same here:

```c
for (i = 0; i < n; i += 16)                                                       // how many entries each one needs
{
    zmm size = i32gather_epi32(structure_number(type(left + i)), STRUCT_SIZE, 4);
    zmm words = mask_mov_epi32(srli_epi32(add_epi32(size, SEVEN), 3), cmpgt_epu32_mask(size, SIXTY_FOUR), ONE);
    zmm first = add_epi32(exclusive_prefix_sum_epi32(words), set1_epi32(total));
    storeu(FIRST + i, first); set_bits(STARTS, first); total += reduce_add_epi32(words);
}
for (w = 0; w < total; w += 16)                                                   // 16 words of any structures
{
    zmm of = add_epi32(popcnt_below(STARTS, w), before), k = sub_epi32(add_epi32(iota, set1_epi32(w)), i32gather_epi32(of, FIRST, 4));
    zmm at = min_epi32(slli_epi32(k, 3), last_word_of(of));                       // 4 bytes, or the last 8 once more, when the size is no multiple of 8
    zmm load = or(LOAD_R11, displaced(source(of), at)), store = or(STORE_R11, displaced(target(of), at));
    rows(row(of) + k, unpacklo_epi64(load, store), unpackhi_epi64(load, store));
}
```

An argument or a result of up to 16 bytes is the same list with the parameter's registers in place of r11 and the target.

**Elements of an initializer.** The stream pass already has brackets and separators as masks. Elements stand in a list with the number of their opening brace:

```c
for (level = 1; level <= deepest; level++)                                        // 1.3 levels on average (A)
    for (i = first[level]; i < first[level + 1]; i += 16)
    {
        zmm in = i32gather_epi32(brace, TYPE, 4), base = i32gather_epi32(brace, OFFSET, 4), nth = sub_epi32(commas_before, i32gather_epi32(brace, COMMAS, 4));
        mask16 array = test_epi32_mask(in, IS_ARRAY);
        zmm member = add_epi32(i32gather_epi32(structure_number(in), FIRST_MEMBER, 4), nth);
        OFFSET[i] = add_epi32(base, mask_mullo_epi32(i32gather_epi32(member, MEMBER_OFFSET, 4), array, nth, size_of_element(in)));
        TYPE[i] = mask_mov_epi32(i32gather_epi32(member, MEMBER_TYPE, 4), array, element_of(in));
    }
```

Then an element is an assignment to a frame slot, and part 1's assignment kernel writes it.

**Constants.** `+ - * << >> & | ^ == < ...` on two vectors of eight 64-bit values are twelve instructions; `permutexvar` over the operator picks one by masks, and a shift left and right by 64 minus the width cuts it to its type.

**`?:`** has its three places already, because the rounds list it with its tokens: a conditional jump at `?`, a move to the result's register and a jump at `:`, a move and a label at the end.

## 3. Instructions and mispredictions a token

Tokens of the whole file, since initializers stand in the declarations' row.

| stage | `sqlite3.c` before | after | `raddbg_main.c` before | after |
| --- | ---: | ---: | ---: | ---: |
| operators by today's functions: structures, constants, `?:`, widths | 1.27 / 0.0071 (C) | 0.38 / 0.0021 (A) | 3.47 / 0.0152 (C) | 0.85 / 0.0033 (A) |
| declarations: elements of initializers | – | – | 2.47 / 0.0023 (C) | 0 / 0 (A) |
| second kernels, 35 instructions an operator | – | 0.32 / 0.0032 (A) | – | 0.86 / 0.0024 (A) |

The share of a group that the kernel takes is assumed: 80% of the structures, 70% of the constants and of `?:`, all elements. 35 instructions an operator is twice what the existing kernels need (15 to 20), for the
extra gathers. Their mispredictions are the ends of four more loops a round.

## 4. Predicted cycles

On `raddbg_main.c`, with the prices of [part 1](part-1.md) (scalar 0.19, vector 0.30, misprediction 37):

| group | operators | today's functions **(C)**, M instructions / K mispredictions | today, M cycles | saved |
| --- | ---: | ---: | ---: | ---: |
| structures by value | 37,700 | 5.70 / 36.9 | 2.35 | 1.57 |
| elements of initializers | 27,300 | 7.30 / 6.7 | 1.60 | 1.31 |
| constants | 15,400 | 3.85 / 5.9 | 0.93 | 0.54 |
| `?:` | 7,000 | 0.70 / 2.0 | 0.20 | 0.09 |
| four more loops a round: 18.8 rounds, 240 chunks, 0.4 mispredictions each | | | | −0.27 |
| **sum** | **87,400** | **17.55 / 51.5** | **5.08** | **3.24** |

"Saved" has the kernels' own cost taken off. On `sqlite3.c` the same kernels find 2,500 constants and `?:` and no structures worth naming. With 6,400 mixed widths, casts and assignments between types, which cost today's functions
0.5 M instructions, it is 0.1 M cycles: this part is for programs like `raddbg_main.c`.

**If this part fails,** the whole still reaches 39.9 M on `sqlite3.c` and 174.6 M on `raddbg_main.c`. Nothing else depends on it.

## 5. C17 cases that break it

| case | detection | cost |
| --- | --- | --- |
| designators, a brace that is missing, a string for an array, a range `[a ... b]` | the element list counts only commas and braces: any `.`, `[` or string directly behind `{` or `,`, or a type that isn't reached by the last level, takes the whole initializer out | today's cursor for that initializer; designators are common in `raddbg_main.c`, and how many elements they cost isn't counted |
| source and target overlap | both bases are the same register and the distance is less than the size | today's function |
| structures with `_Atomic`, `volatile` or `long double` members, vectors, `__int128` | a bit in the structure table | today's function |
| passing by class SSE, or on the stack | the class column; kernels for integer and memory classes only | today's function, in the assumed 20% |
| a constant division by zero, a shift by more than the width, a signed overflow | compares on the operands | today's function, so the message stays |
| side effects and order inside braces | rows stand in today's order; elements are evaluated from left to right as written today | none |

## 6. The cheapest experiment

Before any kernel: count what today's functions for these four groups cost on the 9700X. `perf record` with cycles and mispredictions over `raddbg_main.c`, summed over the 24 functions of the groups (`wf_emit_call_full_cold`,
`wf_call_reg_eval_non_gp_cold`, `wf_emit_rep_movsb_cold`, `wf_init_store_local`, `wf_init_local_mem_cold`, `wf_lower_expr_slice_ex`, `wf_eval_sizeof_size_cold`, `wf_const_cast`, ...), and divide by the 87,400 operators.

**Kill: less than 45 cycles an operator.** Predicted are 58. At 45 the saving is under 2 M, 1% of the program, and the same work on the declarations row pays more.

The second experiment is the initializer pass alone, over the recorded tokens: offsets and types of all elements of `raddbg_main.c` against today's cursor, under 300 lines. Kill: more than a third of the elements leave.

RESULT: {"title": "Second kernels: structures by value, initializer elements, constants, ?:", "sqlite3_mcycles": -0.1, "raddbg_mcycles": -3.2, "confidence": 0.3, "kill": "today's functions for the four groups cost less than 45 cycles an operator on raddbg_main.c"}
