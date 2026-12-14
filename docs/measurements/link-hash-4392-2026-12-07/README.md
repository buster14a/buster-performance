# link_hash word loads (buster#4392)

Raw records for buster14a/buster#4392: `link_hash` reads full words with constant 8-byte memcpy and the last partial
word with a masked byte load (buster PR for #4392). Machine: the 9700X (benchpress), Release, under the lock, each run
`taskset -c 2`. The shared host was busy: each run waited minutes for the lock, so this is a small sample.

## Inputs
4,097 objects (`objs/oN.o`, not kept here) built by `gcc -O1 -c` from one file each: nine data sections `.s0`..`.s8`
with one initialised variable each, and one global `sym_N`; `start.o` defines `_start`. `time.sh` lists them and runs:

    taskset -c 2 ./build/compiler link-foreign --scalar --lanes 1 --time -static -o OUT OBJECTS...

## Timing (`time-before-N.txt`, `time-after-N.txt`)
`symbols` is the `--time` report's symbols phase, in ms; the total is the `link-foreign:` line.

| round | before symbols | after symbols |
|---|---|---|
| 1 | 0.934 | 0.656 |
| 2 | 1.201 | 0.724 |
| 3 | 0.894 | 0.756 |
| 4 | 0.921 | 0.781 |
| 5 | 0.934 | 0.811 |
| 6 | 0.991 | 1.311 |
| median | 0.934 | 0.769 |

Totals (ms): before 19.2–24.6, after 18.8–33.7 (one `open` phase of 24 ms, a cold read, was the outlier there).
The symbols phase is noisy: its spread is wider than the medians' gap. Median symbols is about 18% lower, not proven.

## Disassembly (`disasm-check.txt` is the `link_hash` check)
- Before: `link_hash` is a standalone function with 5 `call memcpy`.
- After: `link_hash` is an inlined-into-callers symbol with no `call memcpy` at all; the full-word loads are movs and
  the tail is a `vmovdqu8 ... {%k1}{z}` masked load. All-binary memcpy calls: 11,601 before, 10,209 after.

## Tests (`test-*.txt`, all exit 0 on the after build)
test-link: 84 programs + 58 rules + 77 libraries, 0 failed. test-foreign --cross-check, test-import --cross-check and
test-bind --cross-check: exit 0.
