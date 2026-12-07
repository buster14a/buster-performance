# Tape designator index (#4387)

A member designator `.name = value` found its member in the tape path's hashed member table, then walked the record's members from the first to learn its index. The fix ([buster14a/buster#4387](https://github.com/buster14a/buster/issues/4387)) stores each member's index in its record beside the table, so the lookup returns it and the walk goes.

## Cycles per entry

Median of five `perf stat -e cycles:u` repetitions, `./build/compiler -c -w` on a generated file of 160,000 entries (`struct W` of M `int` members; designated `.mJ = J` or positional `J`), pinned to CPU 2. Release builds, 9700X (`benchpress`), one lock hold for the whole sweep.

| members | baseline designated | fix designated | baseline positional | fix positional |
| ---: | ---: | ---: | ---: | ---: |
| 25 | 132.2 | 116.8 | 42.3 | 43.9 |
| 100 | 210.9 | 114.4 | 39.3 | 39.4 |
| 400 | 473.7 | 117.0 | 39.4 | 39.6 |
| 1,600 | 1,431.3 | 123.7 | 41.2 | 41.2 |

The baseline is `ed4b2de1c`; the fix is the commit that adds the member index. The sweep ran on the fix before a later correction of which index is stored for records nested inside another record (the stage base). That correction changes the stored value only, not the lookup or insert path, and these inputs are flat records, so the numbers are not re-measured on the final commit.

The issue's own units were measured on a Ryzen 9 7940HS (Zen 4), not this host, so its figures (169, 248, 578, 1,796 designated; 47 to 52 positional) are not directly comparable.

## Files

- `measure.tsv`: the 80 raw points (build, members, form, repetition, `cycles:u`, entries).
- `measure.sh`: the sweep script, run under `~/buster-fast-bench/exclusive.sh` on the 9700X.
- `designators.c`: the nested-anonymous-record probe checked against clang's output (`bad=0 sum=127`).

Reproduce: `./build/compiler -c -w rows/desig-25.c -o out.o` under `perf stat -e cycles:u`, with the input generated as in `measure.sh`'s header.
