# Compile time of two fixes in `buster-wf-opt`: a borrowed register on an edge, and pragmas inside functions (2026-12-23)

For [buster#6100](https://github.com/buster14a/buster/issues/6100) and [buster#6124](https://github.com/buster14a/buster/issues/6124). Both change the optimizing
compiler alone. The question is whether either costs compile time. The gate is 1%.

- **Built** from buster's `main` at `e9e6fbd88` and from each fix on top of it, by the guide's build line for `buster-wf-opt`, with clang 23.1.8 and the Zen 5 version's
  flags. Each at four placements: `.text` moved by 0, 16, 32 and 48 bytes.
- **Run** on the Ryzen 7 9700X, in one hold of the lock: `buster-wf-opt -O2` on `sqlite3.c` 3.53.2, 25 rounds at each placement, the arms in a new random order each
  round (`run.sh`). `again` is a second copy of `main`'s binary, to show what the setup itself can move.
- **Read** with `read.py`: the ratio to `main` of the same round, with a 95% interval, the wider of the one over all 100 rounds and the one over the four placements.

`main` takes 232.3 M user cycles and 463.2 M instructions.

| Arm ÷ `main` | Cycles | Instructions | Mispredicts |
| --- | --- | --- | --- |
| #6100 | 0.9985 [0.9970, 0.9999] | 1.0000 | 1.0003 [0.9988, 1.0018] |
| #6124 | 0.9995 [0.9968, 1.0022] | 1.0003 | 0.9993 [0.9946, 1.0039] |
| `main` again | 0.9969 [0.9958, 0.9979] | 1.0000 | 1.0000 [0.9979, 1.0020] |

**Neither fix costs measurable time.** The same binary read again differs by more than either fix does. #6124 adds about 0.14 M instructions, for one comparison for each
64 tokens of a body. All arms write the same object for `sqlite3.c`.
