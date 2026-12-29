# One reader of specifiers (buster#6202, T3), 2026-12-29

The 9700X comparison of buster#6696 at `7635474fc` with its base, `main` at `dcd5860e2`, and the scripts that compared its answers with
clang's. `wf_bench --sweep` ran after the review, with the corpora `sqlite3,shell,lua33,musl1336,ctest220` and eight code placements.

| Driver | sqlite3 | shell | lua33 | musl1336 | ctest220 | Slowest cell |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `buster-cc` | 1.0011 | 1.0014 | 1.0001 | 1.0014 | 1.0027 | 1.0095, musl1336 at p528 |
| `buster-opt -O2` | 0.9971 | 0.9986 | 0.9981 | 1.0041 | 1.0047 | 1.0090, musl1336 at p1584 |

The columns are the means over the placements, head over base. All 80 cells are within 1%. Two read more at first and were timed
again with twice the copies: `buster-cc`'s sqlite3 at p528 (1.0136, then 1.0091) and `buster-opt`'s musl1336 at p1584 (1.0148, then 1.0090).

- `buster-cc/`, `buster-opt/`: the samples (`raw/`), `report.md`, `manifest` with the hashes of what was compared, `revisions`, `machine`.
- `at.py`: `_Atomic(T)` for 146 types in six places. `vm.py`: types whose size varies, and arrays, in 36 places. `lt.py`: tokens
  behind a type name in 13 places. `tg.py`: `struct`, `union` and `enum` tags in the same and in nested scopes. Each compiles small units with
  clang 23.1.8 and with the drivers, and prints where the refusals differ.
- `objs.sh DRIVER OUT [ARGUMENTS]`: a hash of each of about 3,450 objects, for a comparison of two drivers.

The scripts ran in a cloud container and have its paths. The full test of the specifiers is buster's own, `buster-wf --specs`.
