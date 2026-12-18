# #5396 piece B: the encoder and the object writer deleted (A/B on the 9700X)

buster#5396's second piece deletes `x86_64_encoder.c` and `object_writer.c`. The generated test programs
(`link_program.c`) are GNU assembly that clang assembles now, and the import reads them back. The linker's code
(`link.c`, `import.c`, `foreign*.c`, `executable*.c`) is unchanged but for `import_relocation_types` moving into
`import.c` and the units' placement.

- Base: `d237b628` (buster#5401's head: the bake deleted). Head: `300834c1`.
- Host: benchpress (Ryzen 7 9700X), `run.sh`: both built with `./build.sh --config Release` under the lock.

## The linker on the same objects

The head's `test-link --print-assembly` printed two static programs (`static-functions-no-sizes`: 2,000 workers in 8
units, and 100,000 workers in 8 units), clang assembled them, and each build's `link-foreign -static -e _start` linked
them in whole processes on CPU 2: `time-runs --runs 11 --copies 2` under `ab --rounds 5`, base, head and base-again
(the floor) in a Williams order. Both outputs ran and printed what the generator's model predicts (`status.txt`).
`links.txt` has every process; the rounds' comparisons against base:

| round | 2k wall, head / base-again | 2k user cycles | 100k wall | 100k user cycles |
|---|---|---|---|---|
| 1 | -1.77% / -1.92% | -0.45% / -0.61% | -0.27% / -0.19% | -0.10% / -0.11% |
| 2 | -2.48% / -1.83% | +0.58% / +0.61% | -0.07% / -0.38% | -0.08% / -0.52% |
| 3 | -0.77% / +0.45% | -0.61% / -0.57% | -0.39% / -0.35% | -0.08% / -0.20% |
| 4 | +1.04% / -0.63% | -1.08% / -0.96% | -0.22% / -0.20% | -0.19% / -0.06% |
| 5 | -0.13% / -0.13% | -1.37% / -0.59% | +0.02% / -0.31% | +0.01% / +0.08% |

Head and base-again move together, within 2.5% on the 1.5 ms link and 0.5% on the 57 ms one, with instructions the
same (15.67 M on the small link both ways). Neutral.

## benchmark-executable

3 interleaved rounds (`rows.txt`): 259 shared rows, median head/base 0.9954. Kernels and hashes: neutral. The rows of
generated programs ("N workers") have new inputs: the import's link of clang's objects, with a section symbol per
section and the units' bound undefined symbols as local copies, where the encoder's generator made one symbol per name.
180,000 workers write in 23.0 ms (count 4.0, symbols 1.4, chunks 15.9 ms) where the generator's link took 10.6 ms (count
1.6, symbols 0.18, chunks 7.9 ms): a different input, not a slower writer (the same objects link the same, above).
These are the rows' new baselines.

## The generated programs' benchmarks, new baselines

`baseline.link.txt` (`benchmark-link --linkers link-foreign`), `baseline.foreign.txt` (`benchmark-foreign`) and
`baseline.import.txt` (`benchmark-import`): the head alone, once each, on clang's objects. benchmark-link no longer times
writing the objects (the object writer is gone); it prints their files, bytes and records.
