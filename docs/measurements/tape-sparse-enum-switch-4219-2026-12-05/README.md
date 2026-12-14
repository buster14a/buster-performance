# Tape: an enum switch's sparse values sorted for -Wswitch (buster#4219)

The tape path's `-Wswitch` check (`tape_cc_switch_enum_check`, `src/buster/compiler/c_tape_types.c`) searched the case
list for each case and the enumerator list for each enumerator where the byte table doesn't take the values:
N × (N + 1) compares. The change sorts the enumerators' values (an LSD radix pass for each varying byte), drops aliases
with a vector compare and compress, sorts those with the case values, and counts adjacent equal pairs.

- Base: buster `fe606dc70` (main). Change: `5f25f856b` on `claude/wizardly-planck-n2avpk`.
- Input: `case.py N` (the issue's generator): an enum of N values `0, 32, 64, …`, one case each, no default.
- Host: the Ryzen 7 9700X (`benchpress`), both trees built `./build.sh --config Release` there, the run under
  `exclusive.sh` (`run.sh`; it waited for another session's run, and listed no busy processes as it took the lock).
- `perf stat -r 30 -e task-clock,cycles,instructions`, pinned to CPU 3, of `compiler -c caseN.c`; each object's
  `.comment` is `buster tape` (the path wrote it). Raw output: `perf-9700x.txt`.

| N | base instructions | change instructions | base time | change time |
| ---: | ---: | ---: | ---: | ---: |
| 1,024 | 15,029,511 | 3,677,617 | 0.66 ms | 0.32 ms |
| 2,048 | 51,335,079 | 5,331,885 | 1.61 ms | 0.34 ms |
| 4,096 | 193,912,165 | 9,731,065 | 5.52 ms | 0.53 ms |

The base's whole compile grows 3.4× and 3.8× per doubling of N (the quadratic check dominates); the change's grows
1.45× and 1.83×, the compile's own linear work.

`compile-count.txt`: the instrumented compile count of the frozen `sqlite3.c` (G2, `tools/ci/compile-count.sh check`,
run in a cloud session against the base): 23,791,916 to 23,792,107, +0.000%, within the half percent.
