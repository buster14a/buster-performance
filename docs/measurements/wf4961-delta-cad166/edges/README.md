# Vector operator transitions

Each of the four patches applies **independently** to the tested
[compiler checkpoint](https://github.com/buster14a/buster/commit/3d12123971663e0ae1a831663d927b1e0adb275a).
The underlying compiler is `shelf10` on top of the original
`1c4e6c05de1031a2c9f0b822fff075fa416a6d90` reference. This supplement
was reconstructed from the saved edit ranges when the development
workspace disconnected. Each patch was applied in memory to the
checkpoint and compared with the edited text. The main index
`variants.tsv` covers the preceding builds with executable digests.

* `edge1` uses slots 0 through 28 for ordinary tokens and nine columns of
  eleven entries for operators. A result gives its kind and a bit to
  consume the next lane.
* `edge2` uses a sparse table of XOR differences. The offset search
  in [slotfind.c](slotfind.c) requires each accepting pair to have its
  own slot that no rejected pair touches. The first solution needs no
  extra class bits. In both readers a pair rejected by the rule for
  overlapping operators starts inside an already consumed token.
* `edge3` defers the word or operator touching the right edge to a new
  window. A word occupying the whole window must make progress.
  `edge4` derives the word overlap separately from the operator mask.

## Checks

Use the absolute paths and `R/a0`, `R/cold2` and input tree from
[the measurement guide](../README.md). Extract an independent
`shelf10` tree for each experiment. Change `arm` for another build.
An ordinary `build-variant` invocation alone always reads its pinned
tree, so recompile the edited driver explicitly.

```bash
set -euo pipefail
arm=edge2
"$E/build-variant" "$BUSTER" shelf10 "$R/$arm"
cd "$R/$arm"
git apply --no-index --check "$E/edges/$arm.patch"
git apply --no-index "$E/edges/$arm.patch"
mapfile -t host < "$E/host.flags"
read -r -a compile <<< "$(sed -n 's/^buster-cc compile //p' src/buster/app/drivers.flags)"
read -r -a link <<< "$(sed -n 's/^buster-cc link //p' src/buster/app/drivers.flags)"
clang "${host[@]}" "${compile[@]}" -Isrc -c src/buster/app/cc.c -o candidate.o
clang candidate.o "${link[@]}" -o candidate
taskset -c 2 "$R/cold2" "$INPUTS" verify 1 all "$R/a0" "$PWD/candidate"
clang -O3 "$E/edges/slotfind.c" -o "$R/slotfind"
"$R/slotfind"
for mode in 0 1
do
    clang -O2 -D_GNU_SOURCE -march=native -DBUSTER_WF_CXX="$mode" -Wno-undefined-internal -Isrc "$E/edges/edgetest.c" -o "$R/edgetest"
    "$R/edgetest"
done
clang -O2 "$E/checks/edge.c" -o "$R/diff-test"
taskset -c 2 "$R/diff-test" "$R/a0" "$PWD/candidate" edge 16384
taskset -c 2 "$R/diff-test" "$R/a0" "$PWD/candidate" lex 8192
```

All four builds passed the seven project comparisons, 1,593 units each.
The frozen table check exhausts 65,536 pairs per language mode. The
19 accepting transitions agreed, as did whitespace, word class, event
status and emitted kinds for ordinary bytes. The event handler receives
the original bytes. This check covers the local transition only.
It cannot prove correctness of tiling or C++ language semantics.

Additional identical comparisons with the reference included 12,288
lexical, 4,096 comment and 4,096 literal programs on `edge1`, and
16,384 boundary and 8,192 lexical programs on `edge2`. The latter
included 11,372 diagnoses. Use the same generator binary and seed to
compare results. Further boundary testing of the two overlapping
readers and paired hardware measurements remain open.

| Local instruction trace of wf_lex_tile_core | SQLite | RAD Debugger |
| --- | ---: | ---: |
| shelf10 | 8,097,668 | 37,747,260 |
| edge1 | 8,021,782 | 37,356,302 |
| edge2 | 7,869,988 | 36,574,362 |
| edge3 | 7,057,550 | 35,554,347 |

These observations were transcribed from local trace summaries.
They exclude the other work in the process. Do not rank the complete
compilers by these counts.
