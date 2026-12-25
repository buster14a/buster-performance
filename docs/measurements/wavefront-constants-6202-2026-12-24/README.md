# Wavefront: constant values and one arithmetic (buster #6202, slice C1)

What the pull request states with numbers, on top of #6398. Counts and answers are from a cloud container (4 CPUs, AVX-512) with Ubuntu's clang
23.1.8; the timings are from the Ryzen 7 9700X.

- **`random.txt`:** `wf_opt_test --const-random clang 250000 SEED` for seeds 11 to 14, a million random expressions. clang was asked
  four questions about each, and none was answered differently.

  | Question | Yes | No | Not compared | Wrong |
  | --- | ---: | ---: | ---: | ---: |
  | It has a value | 677,003 | 265,668 | 57,329 | 0 |
  | It is accepted as an integer constant expression | 412,348 | 530,323 | 57,329 | 0 |
  | It is ISO C | 312,004 | 289,502 | 398,494 | 0 |
  | Its value and its type | 677,003 | 265,668 | 57,329 | 0 |

- **`faults-operations.py`:** 57 faults planted one at a time in `c_wavefront_integer.c` and `c_wavefront_constant.c`, each judged by
  `wf_opt_test --const` and `--const-random`. 56 are caught there. The last, a sign that is never negative, is used by
  `__builtin_signbit` alone and is caught by the value fixtures `builtins` and `nan_fold`. The script's entries 9 to 30, 47, 48
  and 64 are not run: they were for a floating type of C1's own, which #6398's took the place of.
- **`faults-evaluators.py`:** 22 faults in `#if`, the lexer and the evaluators, judged by six value fixtures and the `errors` suite.
  20 are caught. The other two leave a symbol or a string of an operand that isn't evaluated in the object. Entry 11 is not run,
  for the same reason.
- **`corpora.sh`, `compare.sh`:** the objects of SQLite, Lua, musl, c-testsuite, three RAD units and the value fixtures from two
  drivers, and how many each side made and how many differ. For the pull request: 2, 33, 1,336, 220, 3 and 408 on each side, and
  none differs, on `buster-wf-cc` and on `buster-wf-opt -O2`.
- **`faults-shortcuts.py`, `faults-shortcuts-readers.py`:** 15 faults in the shortcuts that came with the second sweep. `--const` catches
  5 and the value fixtures and the `errors` suite 5. The other 5 change nothing: the cast sets the type anyway, or the case can't occur.
- **`first/`:** the first sweep, of 5e19f8811 over `main` merged with #6398. `buster-wf-cc` was over the gate: musl's mean was 1.0131 and
  its slowest placement 1.0177, raddbg's 1.0102 and 1.0142. `buster-wf-opt`'s was stopped before its last placement, since the head
  changed; its largest mean was 1.0030.
- **`counts/`:** why. `step.c` (of the record wavefront-record-layout-6117-2026-12-23) counted instructions on 30 of musl's files: 19,488,996 before
  and 19,904,351 after, nearly all of it on floating constants in tables. The four files `units.s` names took 7,188,385 on `main`, 7,571,027 with
  the first head and 7,272,300 with the last. On raddbg, which is too large to step, block counts of an instrumented build
  (`-fprofile-generate`) went from 34,505,478 to 34,948,809 with the first head, on integer constants, and to 34,670,978 with most of the fix.
- **`buster-wf-cc/`, `buster-wf-opt/`:** the sweeps of 76e6d8a04 over `main` 2890cac3e: table, manifest and raw samples. The pull request then merged `main` 9f10350c5, without a conflict, and was compared object by object again.

The scripts have the container's paths in them; they are here as the record of what ran.
