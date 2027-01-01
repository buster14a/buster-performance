# Part 2: jumps, local declarations and frames by lists

Saves **1.2 M cycles on `sqlite3.c`** (2.5%) and **1.5 M on `raddbg_main.c`** (0.8%), predicted. The jumps are written, counted and checked against today's: 0.46 and 0.27 M of it. The local declarations, 0.72 and
1.26 M, are assumed. It doesn't need [part 1](part-1.md): today's walk could read both lists. Marks as in [`whole.md`](whole.md): **(M)** measured on the 9700X, **(C)** counted on Zen 4, **(A)** assumed.

## 1. The mechanism

1. Masks over 64 tokens pick the few tokens that matter for control flow (keywords, braces, the `)` of a head, the `;` that ends a statement without braces or a jump): 0.12 a token.
2. The braces are paired once; then the heads (`if`, `else`, `while`, `for`, `do`, `switch`) are read from the last to the first, so the end of every inner statement is known when the outer one asks for it, and no stack of open statements is needed.
3. Each kind of head writes four entries from a table, a jump or a label or nothing, and a compress drops the empty ones; `break` and `continue` take their target from an array into which every loop wrote its number, outer loops first.
4. Local declarations are found by the same masks and become a list of names with their base type and number of stars, and one short ordered loop gives each name its register or frame slot, as today's rule does.
5. What this removes: the question "which statement is this, and which one is open around it?" at every statement, which today's walk answers with a jump table and a stack of frames: 57 mispredictions a thousand body tokens when a small stack machine does nothing else **(C)**.

## 2. Data and hot loops

| structure | fields | size a chunk | access |
| --- | --- | ---: | --- |
| events | kind u8, token u16 | 2 KB (720 events) | in order |
| lists of heads, braces, jumps, loops | u16 each | 1 KB | in order, heads backwards |
| partner of a brace, end of a statement, next `;`, loop around | u16 an event | 6 KB | by event |
| jumps and labels | token u16, operation and label u32 | 2 KB | in order |
| locals | token u16, type u32, stars u8; then the 64-bit value | 1.5 KB (95 names) | in order |

All of it stays in L1D. The code is 7.0 KB for the jumps **(C)** and about 3 KB for the declarations **(A)**.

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

**Local declarations**, 64 tokens a turn:

```c
u64 at = statement_start & type_token, spec = carry_run(at, type_token);          // the specifiers, from the start of a statement on
u64 in = between(spec_end, semicolon), init = between(assign & in, comma | semicolon);      // depth 0 only
u64 name = ident & in & ~init & behind(assign | comma | semicolon | lbracket), star = cmpeq(k, STAR) & in & ~init;
list(name, iota); list(stars_before(name, star)); list(declaration_number(name));
```

Base types come 16 declarations at a time from a table for keywords and from the name's value for type names. The ordered loop that follows needs no branch: it is the rule of `wf_stmt_local_decl_impl_warm` as it stands today.

```c
in_reg = eligible & (next < used) & ((next < 4) | !pointer);                      // not volatile, not atomic, address not taken, no structure
slot = PICK(in_reg, slot, align(slot, alignment) - size); value = PICK(in_reg, in_register(CALLEE[next]), in_frame(slot)) | type;
undo[u++] = { name, bind[name], next }; bind[name] = value; next += in_reg;       // a scope's end runs the undo list back, as today
```

**Addresses taken** are the names directly behind a prefix `&` in the stream that is there already: one compress and one bit a name, before the loop above. Today each body is scanned for them a second time.

**Frame slots of calls.** An argument that waits in the frame gets its slot in the order of the code, between the locals. Their number is known after part 1's calls pass: a prefix sum over its masks, added to the displacement of the
locals declared behind it, 16 values a turn, before the kernels read them.

## 3. Instructions and mispredictions a body token

| stage | `sqlite3.c` before | after | `raddbg_main.c` before | after |
| --- | ---: | ---: | ---: | ---: |
| jumps and labels: a stack machine over the events, and this pass | 4.3 / 0.058 (C) | 9.1 / 0.006 (C) | 2.9 / 0.025 (C) | 5.4 / 0.006 (C) |
| local declarations, their types and bindings, addresses taken | 6.8 / 0.028 (C) | 3.1 / 0.010 (A) | 7.2 / 0.017 (C) | 4.1 / 0.009 (A) |

"Before" is the whole with part 1 alone. Against today's walk the jumps can't be counted alone, because they are part of its jump table. `sqlite3.c` has 8,426 locals: 437 instructions and 1.8 mispredictions each today with everything
around them, and the assumption is 200 and 0.6.

**Check of the jumps (C).** Labels and jumps, renumbered in the order in which they appear, against today's micro-ops, in every function that lies whole in a chunk and has no `&& || ?: switch goto`:

| | `sqlite3.c` | `lnk.c` | `raddbg_main.c` |
| --- | ---: | ---: | ---: |
| functions compared | 1,195 | 747 | 1,050 |
| the same jumps and labels | **99.6%** | **98.5%** | **86.5%** |

What differs in `raddbg_main.c` is `if` inside statement expressions (its assertions), which go to today's walk in any case. `switch`, `&&` and `||` take part in the pass, or in part 1's kernels, but not in this comparison.

## 4. Predicted cycles

Prices as in [part 1](part-1.md). 1.7 of the jump pass's instructions are vector code at 0.30, the rest scalar at 0.19, 0.21 together. It costs 0.32 cycles an instruction on Zen 4 **(C)**.

| M cycles | `sqlite3.c` | `raddbg_main.c` |
| --- | ---: | ---: |
| jumps: mispredictions −26 K and −26 K, at 37 | −0.98 | −0.95 |
| jumps: 4.8 and 2.6 more instructions a token | +0.52 | +0.68 |
| local declarations: 2.0 M and 4.5 M instructions, 10 K and 12 K mispredictions fewer **(A)** | −0.72 | −1.26 |
| **sum** | **−1.2** | **−1.5** |

**If this part fails,** the whole still reaches 41.0 M on `sqlite3.c` and 172.9 M on `raddbg_main.c`: the jumps then come from the small stack machine, which is counted too, and the declarations from today's function.

## 5. C17 cases that break it

| case | detection | cost |
| --- | --- | --- |
| `do` without braces | the token behind `do` | 7 in the three programs; today's walk for the function |
| statement expressions | braces at a parenthesis depth above 0 | today's walk for the statement |
| a declaration that isn't a plain name: array, function pointer, structure with a body, `static`, `extern`, `_Alignas`, attributes, `typeof`, brace initializer | the token behind the name isn't `=`, `,` or `;`, or a specifier without an entry in the table | today's function for the declaration, one at a time, in order |
| a name declared twice in a function (inner scope) | the ordered loop binds and unbinds in order; the names pass stops at those places | 299 of 8,426 locals on `sqlite3.c`, 3,731 of 23,345 on `raddbg_main.c` **(C)** |
| `goto` into a scope, computed `goto` | labels are events; any variable-length array or `cleanup` in the function | today's walk for the function |
| code that is never reached | today leaves out what follows a jump statement; the pass knows a jump that ends a branch, and not one in the middle of a block | today's objects leave out the same micro-ops, so a block with something behind its jump goes to today's walk |

## 6. The cheapest experiment

The jumps are done: `count/pipe4` prints their instructions, mispredictions and cycles and the comparison. What can still refute this part is the declarations: one pass over the recorded tokens that lists every local's type and place, checked
against what today's compiler binds to the name, under 300 lines, counted on any computer.

**Kill: more than 200 instructions or 0.6 mispredictions a local**, or more than a fifth of the locals leave. For the jumps: more than 3 cycles a body token on the 9700X on `sqlite3.c` (2.1 predicted).

RESULT: {"title": "Jumps, local declarations and frames by lists", "sqlite3_mcycles": -1.2, "raddbg_mcycles": -1.5, "confidence": 0.4, "kill": "more than 200 instructions or 0.6 mispredictions a local variable, or more than 3 cycles a body token for the jumps on the 9700X"}
