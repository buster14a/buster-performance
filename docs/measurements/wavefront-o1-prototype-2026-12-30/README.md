# A prototype of buster-opt's types on the engine's table

For slice O1 of [buster#6202](https://github.com/buster14a/buster/issues/6202). The design that came out of it is the
section "buster-opt's types" of buster's `docs/c-types-and-constants.md`. Base: buster's `main` at `ef7f31cd4`. The
prototype is the branch `claude/sweet-lovelace-dhv39o-wip`. It isn't cleaned up, and its tests aren't rewritten.

These are counts of instructions and comparisons of code, made in a cloud container. Nothing here is a timing.

## Instructions

`counts.tsv` has callgrind's counts for x86-64-v3 builds (`bv3opt.sh`, `icount.sh`, `bcount.sh`). "First" is the first
pull request of the design, "second" has the quick reader of local declarations from `-O2` on as well. The batches are one
process each.

Two parts of `main`'s cost, by the functions that they are in:

- The capture's second reading of all declarations is 2.77% of `shell.i`, 2.18% of `sqlite3.i` and 2.55% of `lnk.i`.
- The alias classes, which no pass reads, are 0.25% of `sqlite3.i`, 0.35% of `shell.i` and 0.27% of `lnk.i`: the prototype
  with and without `-fno-strict-aliasing`.

`buster-cc` takes 1.0000 to 1.0005 of `main`'s instructions.

## The same IR and the same code

- `ircmp.py` compares the IR's text behind B1 for 2,532 units with 43,302 functions (`mkdump.sh` builds a driver that
  writes it): the corpora and buster's own samples. No exit code differs.
- `objclass.py` lists the functions whose machine code differs, without offsets: `functions-O2.txt` and `functions-O1.txt`
  for the first pull request, and `functions-quick-O2.txt` for what the quick reader changes. `xor` marks a function that only
  lost a needless `mov $0,%eax` in front of a call.
- `batchcmp.py` compiles whole corpora in one process: all 1,336 objects of musl, 220 of the c-testsuite and 32 of Lua are
  the same with a header's declarations on demand and without.
- The fixtures `values`, `errors`, `names`, `references`, `sema`, `diag` and `batch` of `wf_gates` pass.
- musl's `strlen`, `memchr`, `memset`, `memccpy`, `stpcpy`, `stpncpy`, `strchrnul` and `strlcpy`, which are optimized for
  the first time, agree with glibc's in 3.6 million random calls at `-O1` and `-O2`, with each string at the end of a page.

`irfit.py` asked whether the alias class of an access fits its type. The scripts have the paths of the session that ran them.
