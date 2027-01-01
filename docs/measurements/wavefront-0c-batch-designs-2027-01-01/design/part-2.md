# Part 2: jumps and local declarations by lists

Saves **1.0 M cycles on `sqlite3.c`** (2%) and **0.7 M on `raddbg_main.c`** (0.4%), predicted. Both halves are written, counted and checked against what today's compiler does, and it is less than I had assumed (1.2 and 1.5 M).
It doesn't need [part 1](part-1.md): today's walk could read both lists. Marks as in [`whole.md`](whole.md): **(M)** measured on the 9700X, **(C)** counted on Zen 4, **(A)** assumed.

## 1. The mechanism

1. Masks over 64 tokens pick the few tokens that matter for control flow (keywords, braces, the `)` of a head, the `;` that ends a statement without braces or a jump): 0.12 a token.
2. The braces are paired once; then the heads (`if`, `else`, `while`, `for`, `do`, `switch`) are read from the last to the first, so the end of every inner statement is known when the outer one asks for it, and each head writes four entries from a table: a jump, a label or nothing.
3. The stream pass hands over where declarations start, and eight declarations at a time are read whole: the first eight tokens of each are eight bits of every mask, and additions inside those lanes find the end of the specifiers, the stars and the name.
4. One ordered loop without branches over names, ends of blocks and starts of functions gives each name its register or frame slot by today's rule.
5. What this removes: the question "which statement is this, and which one is open around it?" at every statement (57 mispredictions a thousand body tokens when a small stack machine does nothing else **(C)**), and "what comes next?" inside every declaration (1.8 mispredictions a local today, 0.15 here **(C)**).

## 2. Data and hot loops

| structure | fields | size a chunk | access |
| --- | --- | ---: | --- |
| events | kind u8, token u16 | 2 KB (720 events) | in order |
| lists of heads, braces, jumps, loops | u16 each | 1 KB | in order, heads backwards |
| partner of a brace, end of a statement, next `;`, loop around | u16 an event | 6 KB | by event |
| jumps and labels | token u16, operation and label u32 | 2 KB | in order |
| starts of declarations, names behind a prefix `&` | token u16 | 0.2 KB | in order |
| names, ends of blocks, starts of functions | one bit a token each | 2.3 KB | in order |
| type, and size with flags | u32 a token each, written only at names | 48 KB touched at 95 places | by token |
| address taken | a bit a function, u64 a name of the unit | touched at 18 places | by name |
| locals | token u16, slot u32, register u8; then the 64-bit value | 1.5 KB (95 names) | in order |

The code is 7.0 KB for the jumps and 6.5 KB for the declarations **(C)**.

**The heads** (`count/ctl3.h`, `pc_bulk3`), the inner loop, once for each head. `PICK(c, a, b)` is a choice by masks that the compiler can't turn into a branch:

```c
for (j = heads; j-- > 0;)
{
    i = head[j]; kind = evk[i]; body = i + HAS_PARENS[kind]; t = evt[body] + 1; x = event_of[t]; f = CLASS[k[t]];     // what the body starts with
    e = PICK(f & BRACE, partner[x], PICK(f & HEAD, end_of[x], next_semicolon[body])) + 3 * (kind == DO);
    key = evt[e]; has_else = (kind == IF) & (k[key + 1] == ELSE); other = event_of[key + 1];
    end_of[i] = PICK(has_else, end_of[other], e);
    dead = NZ(jump_ending_at[key - (k[key] == '}')]) & NZ(has_else);                                                // `if (a) { return x; } else ...` needs no jump over the else
    row[c]     = { key, TEMPLATE[kind][1] + label(j) };                                                              // continue label
    row[c + 1] = { key, TEMPLATE[kind][2] + label(j) + (jump_to_end_of(other) & NZ(has_else) & ~dead) };             // jump back, or over the else
    row[c + 2] = { key, TEMPLATE[kind][3] + label(j) };                                                              // end or else label
    row[c + 3] = { PICK(kind == FOR, first_semicolon[i], evt[i]), TEMPLATE[kind][0] + label(j) };                    // top label
    c += 4;
}
for (j = 0; j < loops; j++) { mask_storeu_epi16(break_to + i, bzhi(~0, length), set1_epi16(4 * j + 2)); ... }        // outer first, inner ones write over it
for (c = 0; c < rows; c += 16) { m = test_epi32_mask(v, v); storeu(out + o, maskz_compress_epi32(m, v)); o += popcnt(m); }
```

Written with plain `?:`, clang makes branches of the choices again, and the pass mispredicts 23 times a thousand tokens instead of 6. Switching that pass of clang off for today's whole compiler changes nothing there
(564.0 to 561.9 K mispredictions on `sqlite3.c`, 0.8% more instructions, same object) **(C)**, so it is a matter of new code only.

**The place of a `for`'s step.** Its micro-ops stand behind the body, its tokens before it. So each `for` cuts the rows in segments, and the press copies them in the order init, condition, body, step: one list entry a segment, two more a loop.

**Eight declarations at once** (`count/decl.c`, `pd_decls`). `LANE` is 1 in each of the eight bytes of a mask, so `+` runs in each declaration on its own. It takes 250 instructions for eight, types and sizes included:

```c
zmm k  = i32gather_epi64(start, kind, 1);                                                   // 8 declarations x 8 tokens
u64 ty = type_keyword(k) | typedef_name | tag << 1 & ident;
u64 e1 = (ty + LANE) & ~ty, spec = (e1 - LANE) & ty;                                        // the first token behind the specifiers
u64 ru = spec | star(k), e2 = (ru + LANE) & ~ru;                                            // the first one behind the stars: the name
u64 ok = e2 & ident & next_is(ASSIGN | COMMA | SEMICOLON) & ~brace_behind_assign;           // any other form leaves
ymm code = sad_epu8(maskz_permutex2var_epi8(spec, WEIGHT, k, WEIGHT + 64), 0);              // the specifiers in any order: their sum picks the type
ymm t = mask_i32gather_epi32(i32gather_epi32(TYPE_OF_SUM, code), named, name_type, tag_or_typedef(spec));
t = mask_mov(t, stars, pointer_to(t) + (popcnt_epi64(stars) - 1 << PTR_SHIFT));             // a pointer's type word by arithmetic
i32scatter_epi32(type_at, ok, start + index(e2), t); i32scatter_epi32(size_at, ok, ..., size_and_flags(t));
list(~ok | comma_behind_name);                                                              // 365 of 7,648 declarations on sqlite3.c: one at a time
```

**Ends of blocks** (`pd_ends`), 64 tokens a turn. A scope's end gives the registers of its names back. Only blocks with a declaration matter, and a carry finds their `}` without a stack:

```c
u64 s2 = addcarry(~closes(1), starts & depth(2)), s3 = addcarry(~closes(2), starts & depth(3));   // a start at depth 2 runs to the next } that closes depth 2
end = s2 & closes(1) | s3 & closes(2) | deeper_closes;                                            // exact for two levels, every } below them
```

**Registers and slots** (`pd_places`), the ordered loop, 72 instructions for a name, a block's end or a function's start. `count` holds for each depth in 4 bits how many registers the names out to there have, so the end of a block needs no undo list:

```c
for (j = 0; j < places; j++)                                                                 // no branch in it
{
    t = place[j]; is_name = flag[j] & 1; f += flag[j] >> 1; count = PICK(new_function, used[f], count); slot = PICK(new_function, frame[f], slot);
    d = 4 * depth[t]; nc = count >> d & 15;
    in_reg = is_name & allowed[f] >> (16 * kind(size_at[t]) + nc) & ~(taken[name[t]] >> f);  // kind: number, pointer, or neither; today's limits of registers as 16 bits each
    slot = PICK(is_name & ~in_reg, align(slot, size_at[t]) - size_at[t], slot);
    out[i] = { t, slot, nc | in_reg << 7 }; i += is_name;
    count ^= (count ^ (nc + in_reg) * 0x1111111111111111) & ~0 << d;                         // this depth, and all below it
}
```

Then 16 locals a turn become values: a shuffle for the register's number, a gather for the type, an unpack with the slot.

**What lost on the way (C).** The first version was a list of names with one gather for each field: 747 instructions a local against today's 437. A second one with fewer fields had 386. Reading whole declarations out of one register made the difference.
And `count/pipe4` shows the same for the scopes: tables of 128 entries in registers cost a third of the gathers.

## 3. Instructions and mispredictions a body token

| stage | `sqlite3.c` before | after | `raddbg_main.c` before | after |
| --- | ---: | ---: | ---: | ---: |
| jumps and labels: a stack machine over the events, and this pass | 4.3 / 0.058 (C) | 9.1 / 0.006 (C) | 2.9 / 0.025 (C) | 5.4 / 0.006 (C) |
| local declarations: types, places, bindings, addresses taken, and those that leave | 6.8 / 0.028 (C) | 5.5 / 0.003 (C) | 7.2 / 0.017 (C) | 7.2 / 0.004 (C) |

"Before" is the whole with part 1 alone. Against today's walk the jumps can't be counted alone, because they are part of its jump table.

The declarations by step, instructions a body token **(C)**:

| step | `sqlite3.c` | `lnk.c` | `raddbg_main.c` |
| --- | ---: | ---: | ---: |
| starts, prefix `&` and bodies of structures, handed over by the stream pass | 0.71 | 0.70 | 0.71 |
| ends of blocks | 0.90 | 0.90 | 0.90 |
| eight declarations at once | 0.52 | 0.72 | 0.63 |
| names behind a comma, members of structures | 0.15 | 0.31 | 0.31 |
| addresses taken | 0.13 | 0.17 | 0.17 |
| registers and slots | 2.50 | 2.99 | 2.89 |
| bind and unbind, clear | 0.39 | 0.50 | 0.43 |
| a scan ahead for prefix `&` in functions longer than a chunk, 0.6 for each of their tokens | 0.07 | 0.16 | 0.31 |
| **sum** | **5.37** | **6.45** | **6.34** |
| instructions a local without the first and the last row, today 437 and 444 | 279 | 247 | 271 |
| mispredictions a local, today 1.8 and 1.07 | 0.13–0.18 | 0.09–0.12 | 0.09–0.11 |

**Check of the jumps (C).** Labels and jumps, renumbered in the order in which they appear, against today's micro-ops, in every function that lies whole in a chunk and has no `&& || ?: switch goto`:

| | `sqlite3.c` | `lnk.c` | `raddbg_main.c` |
| --- | ---: | ---: | ---: |
| functions compared | 1,195 | 747 | 1,050 |
| the same jumps and labels | **99.6%** | **98.5%** | **86.5%** |

What differs in `raddbg_main.c` is `if` inside statement expressions (its assertions), which go to today's walk in any case. `switch`, `&&` and `||` take part in the pass, or in part 1's kernels, but not in this comparison.

**Check of the locals (C).** The value that the pass gives each name, against what today's compiler binds to it:

| | `sqlite3.c` | `lnk.c` | `raddbg_main.c` |
| --- | ---: | ---: | ---: |
| locals in functions of up to 6,144 tokens | 7,917 | 8,023 | 14,003 |
| handled; the rest goes to today's function | 98.5% | 89.7% | 88.1% |
| of those, the same type | 100% | 99.97% | 99.99% |
| of those, the same type and the same register or slot | **99.45%** | **98.86%** | **98.65%** |
| names found that today's compiler doesn't record | 11 | 2 | 0 |
| the same type and place, with functions of up to 60,000 tokens in one piece | 99.48% | 96.51% | 96.84% |

- The places differ in 14, 39 and 53 functions. In 54 of these 106 the first local differs already, so a register was taken or free at the function's start that the recording doesn't show. I didn't trace each of the others; the compiler, whose objects must stay identical, has to.
- The 11 names on `sqlite3.c` are pointers to `volatile`, which a second path of today's compiler binds without telling the recorder.
- Half of what leaves are brace initializers (525 and 1,203). Their types and places could be handled, but their elements are part 3's.
- Two programs that I hadn't seen while writing the pass: `shell.c` 99.77% of 1,725 locals, `radbin_main.c` 99.12% of 3,084.
- In a long function one difference moves every slot behind it, hence the lower numbers there. A local costs the same: 254 to 295 instructions.
- **Cut functions.** 11% of `sqlite3.c`'s body tokens, 26% of `lnk.c`'s and 51% of `raddbg_main.c`'s are in functions longer than a chunk. At a cut the pass carries `count`, `slot` and the open blocks over. But whether a name's address is taken must be known for the whole function before
  its first declaration, so such a function is scanned for prefix `&` once ahead. The scan is counted, the cut itself isn't built.

## 4. Predicted cycles

Prices as in [part 1](part-1.md). 1.7 of the jump pass's instructions are vector code at 0.30, the rest scalar at 0.19, 0.21 together. The declarations look things up in memory, so they are priced by their cycles here, 2.23 and 2.50 a body token with the scan ahead, times 0.55.

| M cycles | `sqlite3.c` | `raddbg_main.c` |
| --- | ---: | ---: |
| jumps: mispredictions −26 K and −26 K, at 37 | −0.98 | −0.95 |
| jumps: 4.8 and 2.6 more instructions a token | +0.52 | +0.68 |
| local declarations: mispredictions 14.3 to 1.7 K and 23.6 to 5.9 K | −0.47 | −0.66 |
| local declarations: the work, 0.69 to 0.67 and 1.95 to 2.20 | −0.02 | +0.25 |
| **sum** | **−1.0** | **−0.7** |

**If this part fails,** the whole still reaches 39.9 M on `sqlite3.c` and 171.0 M on `raddbg_main.c`: the jumps then come from the small stack machine, which is counted too, and the declarations from today's function.

## 5. C17 cases that break it

| case | detection | cost |
| --- | --- | --- |
| `do` without braces | the token behind `do` | 7 in the three programs; today's walk for the function |
| statement expressions | braces at a parenthesis depth above 0 | today's walk for the statement |
| a declaration that isn't a plain name: array, function pointer, `static`, `extern`, `_Alignas`, attributes, `typeof`, brace initializer, a typedef of an array or a function | the lane's form, or a type without an entry in the table | 1.5%, 10.3% and 11.9% of the locals: today's function for the declaration, in order, with the registers and slots that the ordered loop has at that place |
| members of a structure declared inside a function look like locals | `{` behind `struct` or `union` and maybe a tag: the names up to its `}` are taken out again | 11, 40 and 82 structures; in the counts |
| `struct __attribute__((…)) {` | the token behind `struct` is neither a name nor `{` | none seen; today's walk for the function |
| a name declared twice in a function (inner scope) | nothing to detect here: each declaration has its own place, and part 1's scope pass finds the right one for each use | 0 wrong of 206,367 uses in the three programs **(C)** |
| more than 15 levels of blocks with declarations | the depth bytes, tested once a chunk | none seen; today's walk for the function |
| `goto` into a scope, computed `goto` | labels are events; any variable-length array or `cleanup` in the function | today's walk for the function |
| code that is never reached | today leaves out what follows a jump statement; the pass knows a jump that ends a branch, and not one in the middle of a block | a block with something behind its jump goes to today's walk |

## 6. The cheapest experiment

Both passes exist. What is open is their price on Zen 5, and the 9700X can tell without any change to the compiler:

```sh
EXTRA=-DDECLS ./build.sh BUSTER_TREE
taskset -c 5 ./pipe4 sqlite3 6144    # the line "control in bulk": jumps and labels
taskset -c 5 ./decl sqlite3 6144     # the line "sum": local declarations without the stream's share
```

**Kill: more than 5 cycles a body token for both together on `sqlite3.c`**, where 3.4 are budgeted and today's code needs 5.2. Each half can also be kept alone: the jumps pay up to 2.9 cycles a token, the declarations up to 2.2.

The version before this one had another kill number for the declarations: 200 instructions or 0.6 mispredictions a local. The count missed the first (279) and beat the second (0.18). I kept the pass because its cycles are below today's in spite of that, by 0.5 and
0.4 M; on `raddbg_main.c` that is a seventh of what these functions cost, and only mispredictions pay for it.

RESULT: {"title": "Jumps and local declarations by lists", "sqlite3_mcycles": -1.0, "raddbg_mcycles": -0.7, "confidence": 0.4, "kill": "count/pipe4 and count/decl on the 9700X: more than 5 cycles a body token for jumps and local declarations together on sqlite3.c"}
