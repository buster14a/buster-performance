```c
void f(const int c, const struct S *s, int x)
{
    c = 2;
    s->a[1] = 2;
    (x + 1) = 3;
    x ? c : x = 4;
    fs().n = 5;
    &(x + 1);
}
```

All of these compile in both drivers on `main`. Whatever the operand had left behind, a register or a stack slot, was stored to.

**This costs more than the 1% gate allows, and I have found no way below it** ([Speed](#speed)). It needs an exception from the maintainer or stays here.

## What changes

`=`, the compound assignments, `++` and `--` need a modifiable lvalue (C17 6.3.2.1p1): an object that is neither `const` nor an array nor a structure with a `const` member. `&` needs an object or a function, and no `register` variable. The typer knows all of that about an expression and is too slow to be asked about each store. So -O0's walk marks the statement:

- Each name that is read ORs its type's code into one word, and each member whose type mentions a `const` a bit. A value that may look like an object and be none leaves a bit, too: a call's structure, that of a `,`, a `?:`, a block, a `long double` in its slot, and a cast in front of an assignment. The next statement begins with none.
- The branch that an assignment takes anyway, where the walk applies it, tests that word. Without a mark the store is right. No other operator pays for it.
- With one, the tokens in front of the operator are looked at (`compiler/lower_place.c`), whose place the walk has stored: the last four settle most. For a longer operand the last 64 tell whether names, members and elements make it up, and the types are followed from the first name on. The rest goes to the types' walk.
- `register` is asked of the binding (`wf_place_is_register_cold`), and only in a function that has such a variable or parameter. The parameter reader says which ones have it. Whether a structure has a `const` member at any depth is asked once for each structure (`wf_place_has_const_cold`), so there is no limit to the depth.

`buster-opt` looks at the same four tokens for each store, and behind that goes through the same functions. So both drivers refuse the same programs with the same words.

Refused as well: the address of what has none (`&(x + 1)`, `&f()`, `&(T)x`, `&(x, *&y[1])`), `v[0] = 1` for a `void *v`, `sizeof` and `_Alignof` of a bit-field, a store in an operand that isn't evaluated, `p -= q` for two pointers, `return T;` for a typedef T, and a keyword as an operand. `p[i]` for a `void*` is void at -O0, too. A prototype that is still to be read isn't read behind an error any more: it came out without parameters, and -O0's code for a function whose error the optimizer alone had found then refused its calls.

`wf_check_lanes_cold` of #6656 took the `*` of `(V *)p` for a product with the type V as its left operand, which this refuses. It knows types by name now, as it knows `__typeof__(...)` since #6712.

## Speed

`wf_bench --sweep` on the 9700X, this branch at `05fd59073` over #7000's `e841bd100`, eight placements, all eight corpora. The head behind it differs in one line of cold code and in the layout made from it.

**`buster-cc`**, slowest placement 1.0224, **over the gate**:

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0112 | 1.0079 | 1.0140 | 1.0185 | 1.0138 | 1.0157 | 1.0141 | 1.0145 | **1.0137** | 1.0185 | 1.0014 | 1.49% |
| shell | 1.0090 | 1.0080 | 1.0077 | 1.0142 | 1.0103 | 1.0120 | 1.0099 | 1.0076 | **1.0099** | 1.0142 | 1.0052 | 0.86% |
| lua33 | 1.0193 | 1.0171 | 1.0138 | 1.0224 | 1.0150 | 1.0137 | 1.0170 | 1.0140 | **1.0166** | 1.0224 | 1.0027 | 1.13% |
| musl1336 | 1.0161 | 1.0143 | 1.0105 | 1.0151 | 1.0091 | 1.0127 | 1.0143 | 1.0126 | **1.0131** | 1.0161 | 1.0002 | 1.18% |
| ctest220 | 1.0025 | 1.0070 | 1.0047 | 1.0054 | 1.0015 | 1.0039 | 1.0044 | 1.0003 | **1.0037** | 1.0070 | 1.0102 | 1.47% |
| raddbg | 1.0141 | 1.0127 | 1.0117 | 1.0168 | 1.0122 | 1.0158 | 1.0126 | 1.0144 | **1.0138** | 1.0168 | 1.0004 | 1.01% |
| radbin | 1.0077 | 1.0093 | 1.0134 | 1.0116 | 1.0118 | 1.0122 | 1.0096 | 1.0125 | **1.0110** | 1.0134 | 1.0017 | 1.68% |
| lnk | 1.0132 | 1.0122 | 1.0115 | 1.0168 | 1.0159 | 1.0181 | 1.0177 | 1.0159 | **1.0152** | 1.0181 | 0.9999 | 0.85% |

`buster-opt` and `buster-cxx` are timed again once the review has cleared this. The last time `buster-opt` was at 1.0083 to 1.0149, slowest 1.0177.

**What the check costs, on `sqlite3.c`:** 82,600 names at three instructions each, 29,600 members at two, a store at each operator, and 14,600 assignments that test the mark. That is 1.5% more instructions, 1.4% on `shell.c` and 1.5% on the RAD Debugger's programs. The designs that I built and timed or counted on `main`'s new walk:

| design | instructions, `sqlite3.c` | time, `sqlite3.c` |
| --- | --- | --- |
| marks for each operand, tested at each operator (this branch before) | +2.1% | |
| no marks, a look at the last tokens at each assignment | +3.3% | 1.028 |
| the function's `const` locals mark all of its statements | +2.6% | |
| one mark for a statement, tested where an assignment is applied | +1.8% | 1.016 |
| the same, with casts, enums and literals not marked for nothing (this) | +1.5% | 1.014 |

On the old walk, a call for each store (1.0235), a log of the stores that is read once per scope (1.0310) and a scan of each body in front of the walk (+3% instructions) cost more, too.

## Tests

- `diag/errors.txt`: 266 new rows for both drivers. `sema/known.tsv`: 160 known failures of the type tables are gone; 51 are left of 23,176 cells.
- `register`: 116 functions with the variable's name declared again in every way, as a parameter, a tag, a member, a label, in a `for` and in a nested block: all right with both drivers. 1 to 3,000 functions with such a parameter, of five kinds, and 122 batches. Structures with a `const` member 1 to 3,000 levels down are refused at each.
- `register` parameters: 13,572 functions with it in every place of a list, crossed with declarators, names in parentheses and kinds of functions, as clang says.
- `values/modifiable.c`: what looks like a value or a `const` object in front of the operator and is none, run and compared with clang.
- **Against clang, accept or refuse, both drivers** ([record](https://github.com/buster14a/buster-performance/tree/main/docs/measurements/wavefront-modifiable-lvalues-6496-2026-12-30)):
  - `slots.py`: 98 kinds of values of ten types as the target of 21 kinds of stores, 20,580 functions. The drivers take 348 that clang refuses: `v++` for a vector, which gcc takes, and 12 on which clang crashes.
  - `castp.py`: 10,192 stores through casts, `*(int *)&c = 1` and the like. No difference. An earlier version of this branch had passed all gates and refused 864 of the 4,303 valid ones.
  - `gap.py`: 17 heads of a statement x 21 chains of prefix operators x 18 operands x 3 stores, 19,278 functions. No difference.
  - `atomst.py`: 480 stores and steps of atomic objects. The drivers take `p += 1` for an `int *_Atomic p`, which C17 6.5.16.2p1 allows and gcc takes.
  - `storefuzz.py`, `storefuzz2.py`: random stores with `const` at every level through 20 kinds of steps, one function each, 50,000 of them on this head. No difference.
  - `lvfuzz.py`: 400,000 random nested expressions with `&`, `++`, `--` and assignments, of which clang refuses 33,426. No difference.
  - `headfuzz.py`: every store behind every head of a statement, 1,247 units. No difference.
- All 3,188 objects of the eight corpora are the same as `main`'s, from both drivers.
- All 20 gate groups that `wf_gates` names besides `msan`, `tsan` and `versions` pass on this head in a cloud container.

**Still accepted:** what is in an `inline` function that nothing calls ([#6501](https://github.com/buster14a/buster/issues/6501)), and `_Generic`'s associations that aren't chosen ([#6489](https://github.com/buster14a/buster/issues/6489)).

Part of #5564 and #6496.

---
Agent session: [private session](https://claude.ai/code/session_01TiDLnskDKk5bx5VAktyL2k)
Model: Anthropic / claude-opus-5-6


---
_Generated by [Claude Code](https://claude.ai/code)_
