# Declarators, `_Alignof` and attributes: compile time

28 December 2026 · Ryzen 7 9700X · [PR #6647](https://github.com/buster14a/buster/pull/6647)

**Both drivers are within the 1% gate.** Each ratio is head over base; the last column is main against itself.

| Driver | Corpus | Mean of eight placements | Slowest placement | Main again |
| --- | --- | ---: | ---: | ---: |
| `buster-cc` | sqlite3 | 0.9999 | 1.0036 | 0.9989 |
| `buster-cc` | shell | 1.0011 | 1.0042 | 1.0012 |
| `buster-cc` | lua33 | 1.0011 | 1.0043 | 1.0009 |
| `buster-cc` | musl1336 | 0.9981 | 1.0042 | 1.0001 |
| `buster-cc` | ctest220 | 0.9996 | 1.0015 | 1.0071 |
| `buster-opt -O2` | sqlite3 | 1.0008 | 1.0043 | 1.0012 |
| `buster-opt -O2` | shell | 1.0001 | 1.0034 | 0.9995 |

- `cc-44fe9dcb1a`: head `44fe9dcb1a457d2fb322354c5ba6cd6c491d6485`, base `4760dd931d9d336ad1a56b89a08ddd9163f55aed`.
- `opt-a850f32cd6`: head `a850f32cd6b3077a8635a2e8b21f0cf382137cfc`, base `8aa3ab2c3cb1e6afd8950d7cfe9e881e7559b835`.

Neither is the head that was queued, `d6e0c06bbcc11b0556d668d86dddb406665a2a8f`, which only merges `main` again. The change to
`src/buster` against `main` is the same at all three: `git diff BASE HEAD -- src/buster | git patch-id --stable` gives
`b28c373ea3c669c32d2a9617e43e21def4292448`. `main`'s own changes in between were not timed with it.

## Earlier heads

`buster-cc` was within the gate at both: at most 1.0077 at any placement of eight corpora in `cc-f2358540dc` (base `5f6794715e`),
and at most 1.0055 of five in `cc-af54b7b1e5` (base `100934651f`).

Each directory has the sweep's manifest, with the hashes of the drivers and the inputs, its raw samples and its log. The two in
the table also have `report.txt`, what `wf_bench --sweep report` said.

```sh
BUSTER_SWEEP_CORPORA=sqlite3,shell,lua33,musl1336,ctest220 BUSTER_SWEEP_BASE=4760dd931d9d336ad1a56b89a08ddd9163f55aed \
    build/wf_bench --sweep build DIR INPUTS 44fe9dcb1a457d2fb322354c5ba6cd6c491d6485
BUSTER_SWEEP_DRIVER=buster-opt BUSTER_SWEEP_BASE=8aa3ab2c3cb1e6afd8950d7cfe9e881e7559b835 \
    build/wf_bench --sweep build DIR INPUTS a850f32cd6b3077a8635a2e8b21f0cf382137cfc
```
