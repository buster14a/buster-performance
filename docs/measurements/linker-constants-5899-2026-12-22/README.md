# --merge-strings merges constants and wide strings (buster#5899), 2026-12-22

[buster#6093](https://github.com/buster14a/buster/pull/6093) puts loaded `SHF_MERGE` sections of constants of 2 to 64 bytes, and of
strings of 2- and 4-byte characters, through the string literals' maps. #5899 asks that on buster's own 45 objects, linked
`-static`:

- the step costs at most 0.5 ms on one lane and 0.2 ms on the default lanes;
- the constants take 51,588 bytes;
- and that default links stay within +1% of main's, at the upper end of the 95% interval, with the same bytes on 1 and 8 lanes.

## Result

- **Cost:** +0.382 ms [0.373, 0.389] on one lane and +0.138 ms [0.129, 0.149] on the default lanes, by the merge's own time
  (`--time`'s `merge-strings`), this branch's less main's. Met. Whole links say the same with more noise: +0.388 [0.027, 0.629]
  and +0.171 [-0.001, 0.330].
- **Default links:** all ten rows are within main's; the highest upper end is +0.87%. Met.
- **Size:** 81,132 bytes, from 233 KB. **The issue's 51,588 was a wrong figure:** it counted the distinct constants without
  their alignment. Six of the program's `.rodata.cst16` sections are aligned to 64, for 16-byte tables of `_Alignas(64)`, and a
  constant keeps its section's alignment. LLD does the same and takes 122,340, since it gives every constant of a size the
  largest alignment that one of the sections has. GNU ld doesn't merge a section that is aligned past its entries.

### Whole links

Medians of the rounds at four 16-byte offsets of the code, averaged; 95% intervals from resampling the rounds (`scripts/whole.py`).
Buster's objects have four holds, the others two.

| Input | Lanes | main, ms | here, ms | Default options (limit +1%) | main, merging | here, merging | `--merge-strings` |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| buster's 45 objects | one | 52.22 | 52.21 | -0.02% [-0.41, +0.66] | 56.44 | 56.81 | +0.67% [+0.45, +0.85] |
| buster's 45 objects | default | 24.04 | 23.97 | -0.28% [-0.71, +0.18] | 25.55 | 25.66 | +0.41% [-0.12, +0.93] |
| 512 C objects | one | 42.16 | 42.25 | +0.21% [-0.03, +0.39] | 44.37 | 44.47 | +0.22% [+0.03, +0.42] |
| 512 C objects | default | 16.25 | 16.28 | +0.18% [-0.22, +0.60] | 17.34 | 17.41 | +0.35% [-0.18, +0.81] |
| 512 C objects, `-g` | one | 64.98 | 65.32 | +0.53% [+0.00, +0.87] | 67.60 | 67.74 | +0.20% [-0.17, +0.58] |
| 512 C objects, `-g` | default | 25.41 | 25.39 | -0.05% [-0.85, +0.63] | 26.39 | 26.34 | -0.18% [-0.80, +0.38] |
| 128 C++ objects | one | 28.79 | 28.78 | -0.03% [-0.15, +0.11] | 29.01 | 29.00 | -0.06% [-0.21, +0.08] |
| 128 C++ objects | default | 10.36 | 10.36 | +0.01% [-0.49, +0.56] | 10.52 | 10.52 | -0.03% [-0.55, +0.53] |
| 128 C++ objects, `-g` | one | 154.93 | 154.18 | -0.48% [-1.17, +0.14] | 155.35 | 155.33 | -0.01% [-0.85, +0.74] |
| 128 C++ objects, `-g` | default | 52.89 | 52.80 | -0.17% [-0.52, +0.29] | 53.20 | 53.47 | +0.51% [+0.16, +1.03] |

### What the cost is made of

By timestamps in a throwaway build (`scripts/inst.py`), one lane, us, main's against this branch's: the sections' selection 385 >
414, the plan 7 > 13, the strings 1,412 > 1,410, the constants' pass 0 > 177, the symbols 334 > 392, the references 1,718 > 1,765,
debug information 97 > 93. The first version took 1.9 ms more on one lane, nearly all of it outside of the pass: the string
references' check called `memcpy` with a variable size, and a rule for hand-written references took two tables of clang's for such
ones, which copied the 1.7 MB pool.

## What was run

- **Base:** main `10f4e91a84`. **Head:** `fa9a6c92d4`; the later commits, to `7bd57cd68d`, change only tests and documentation. Both built for znver5 with
  CI's toolchain in a container and shipped.
- **Whole links:** `scripts/hold.sh`, each round every configuration once in a new order; `scripts/all.sh` is the queue.
- **The merge's cost:** `scripts/cost.py` on the four holds of buster's objects.

## Checks

- `test-foreign`: 1,830 checks of the merge, with a program for each of 13 sizes and alignments, on 1, 2, 3 and 8 lanes and after
  section GC, and one with all of them; `tests/foreign/daemon.c`: 1,223. `scripts/faults.py` plants 22 faults, one at a time, and
  one of the two fails on each (`faults.txt`). Four survived the first version of the tests, which were extended for them.
- **Every reference of real code** (`scripts/refs.py`, `refs.txt`): in the outputs with and without the option, what each reference to
  a merged section reaches is the same bytes: 490,087 in buster's objects, and 31,665 in the objects of libm, libstdc++ and
  libcrypto linked whole. With one place in each pool off by 16 bytes, the comparison finds the three references to them. 114 math
  functions give the same results on 800 arguments (`scripts/math.c`).
- Buster's own compiler, linked both ways, passes `test-link`, `test-import`, `test-executable` and `test-lanes` on the 9700X
  (`selfrun.txt`).
- `scripts/fuzz.py`, random edits of five or six objects through the daemon, constants and references to them among them, each output
  against a fresh link's bytes: 12 rounds, 1,647 edits, 868 of them patched, none different (`fuzz.txt`).
- Memory, Address and ThreadSanitizer: `test-foreign`, `test-executable` and the daemon's test, no reports (`sanitizers.txt`).

`census.txt` has the inputs' mergeable constants and the references to them (`scripts/census.py`). The Python here is for this
record alone.
