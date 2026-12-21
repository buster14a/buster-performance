# C semantics as class bytes: check programs (buster#4961, 2026-12-21)

The programs behind `docs/c-semantics-bytes.md`, which [buster#5682](https://github.com/buster14a/buster/pull/5682)
adds: one checks the byte rules for integer promotion, the usual arithmetic conversions and code-free integer
conversions; one checks the three gadgets that prove which operations stay ordered; one holds design oracles for
scopes and pointer pairs. These are correctness checks, not timings: nothing here was measured on the 9700X and the
document claims no throughput.

## Environment

- A cloud session container, `Intel(R) Xeon(R) Processor @ 2.30GHz` with AVX-512 VBMI, Linux 6.18.44.
- `Ubuntu clang version 23.1.8 (++20261215074230+8bd1f7f0e771-1~exp1~20261215074251.108)`.
- `gcc (Ubuntu 13.3.0-6ubuntu2~24.04.1) 13.3.0`.

## `class_bytes.c`

```sh
clang -std=c17 -O1 -mavx512f -mavx512bw -mavx512vbmi -w class_bytes.c -o class_bytes && ./class_bytes
```

```text
promotion and usual-arithmetic mismatches over 20 x 20: 0
integer conversion pairs that need no code: 31 of 64
integer conversion result-bit mismatches after the pair's action: 0
integer conversion rule mismatches over 8 x 8: 0
```

The first line compares, for every pair of 20 arithmetic types (the six narrower than `int`, `int` to
`unsigned __int128`, the three floating types and their complex types), the class byte the vector rule gives with the
one `_Generic` selects for `(A)0 + (B)0`. The rule is `vpermb` for promotion, then
`blend(same_tier, max(p, q), p | q) | ((p | q) & 4)`.

The other lines are about integer conversions of values held in 64 bits as their own type extends them,
`held(x) = (uint64_t)x`. The rule gives one action for an ordered pair of types (S, D): nothing, or re-extend the held
bits as D extends. Nothing when D is 64-bit, when S and D have the same size and signedness, or when D is wider and
the conversion is not from a signed to an unsigned type. Against the compiler's own `(D)(S)v` over 100,000 values a
pair (each single bit, all ones, zero and random values), two things are compared:

- **Pair-level eligibility.** The rule says "nothing" exactly when no tested value's held bits change: 0 mismatches
  over the 64 pairs, 31 of which need no code. This is a statement about pairs, not values: `int` to
  `unsigned short` needs the re-extension although the value 1 is already in the destination's form.
- **Result bits.** After the pair's action the held bits equal `held((D)(S)v)` for every tested value: 0 mismatches.

The first form of the rule, "any widening is free", failed the eligibility check on three pairs (`signed char` to
`unsigned short`, `signed char` to `unsigned`, `short` to `unsigned`), in the check's earlier output format:

```text
conv 0->3 rule_nop 1 differs 1
conv 0->5 rule_nop 1 differs 1
conv 2->5 rule_nop 1 differs 1
integer conversion rule mismatches over 8 x 8: 3
```

## `gadgets.py`

```sh
python3 gadgets.py clang
python3 gadgets.py gcc
```

```text
clang: 72 probes, 0 mismatches
gcc: 72 probes, 0 mismatches
```

The circuit is `g1 = NOR(a, b)`, `g2 = NOR(g1, a)`, `g3 = NOR(g2, g1)`. For each of its four inputs, each gate and
each of the two values a gate can have, the script writes a translation unit that is valid only if the gate has that
value, in each of the three encodings (macro definedness, typedef or function, array size), and runs the compiler with
`-std=c17 -pedantic-errors -fsyntax-only -w`. A probe counts as a mismatch when the compiler accepts it and the truth
table says otherwise, or the reverse.

## `oracles.py`

```sh
python3 oracles.py clang
python3 oracles.py gcc
```

```text
clang: 18 oracles, 0 mismatches
gcc: 18 oracles, 0 mismatches
```

Design oracles from the review of [buster#5682](https://github.com/buster14a/buster/pull/5682): translation units
whose validity a scope map or a pointer check built from the document must reproduce, compiled with
`-std=c17 -pedantic-errors -fsyntax-only`. Nine are scopes that no brace opens or closes (an unbraced `for` whose
declaration hides a typedef and restores it after the loop, a parameter, a prototype) and nine are pointer pairs
(comparison, subtraction and assignment across a qualifier, a qualifier one level down, an incomplete pointed-to type).
