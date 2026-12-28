# Library functions under their builtins' names (buster#6555, PR buster#6652)

`wf_bench --sweep` on the Ryzen 7 9700X: main against the pull request, main, head, head, main, at eight placements.

| Directory | Driver | Head | Corpora | Slowest placement | Result |
| --- | --- | --- | --- | ---: | --- |
| `6555-cc` | `buster-cc` | `afaa751fd` | sqlite3, shell, lua33, musl1336, ctest220 | 1.0087 | within 1% |
| `6555-opt` | `buster-opt -O2` | `afaa751fd` | the same | 1.0089 | within 1% |

Each directory has the table (`report.txt`), the hashes of what was compared (`manifest`), both revisions and the raw results (`raw-CORPUS.tar.xz`).

`6555f-cc` is the exact head `75657431b` over the main it was merged with, `5f6794715`, on sqlite3 and shell: slowest placement 1.0045, within 1%.

`6555g-cc` is `buster-cc` at `4166364d9` over `1c4e6c05d`, on sqlite3 and shell: slowest placement 1.0016, within 1%.

`6555f-opt` is `buster-opt -O2` at `75657431b` over `5f6794715`, on sqlite3 and shell: slowest placement 1.0068, within 1%.
