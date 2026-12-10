# cpu_supports, popcount and reduce_* faults (2026-12-09)

Each fault alone, built (`./build.sh --jobs 3`, Develop) and `compiler test-tape` run in a worktree at the named head;
"caught" means test-tape failed.

## List 5 (13 faults, cpu_supports's spelling scan, at 451476ebb)

12 caught. Survivor 3 (`bool closed = at != first || true`, a scan without a string literal): I first called it
equivalent and dropped the term. It wasn't: the builtin never tested its argument count, so `__builtin_cpu_supports()`
(an empty `()` scans as spelled) read args[0], a slot an earlier value left. After `__builtin_cpu_supports("popcnt")`
in the statement before (or its `if`), that slot is the old literal and the path compiled clang's error. 0e8e27d2a
tests argc first; list 5c's fault 0 is caught by the two refusals it adds.

## List 5b (12 faults, the same at 5a0a745ac, after the scan's prefix test)

12 caught.

## List 5c (2 faults at 0e8e27d2a)

- 0, the argument count not tested: caught ("of nothing after one of a literal").
- 1, the strings section not tested: survives, unreachable. The scan takes only string literals without a prefix (a
  `u8` mark too), and the count exactly one, so the argument is a plain literal, which is always in the strings
  section. The test stays because the bytes read are that section's (`v->disp`).

## List 6 (18 faults, popcount, reduce_*, the driver's reduce row and the scan's prefix test, at a35c2c2af)

16 caught. Survivors, both unreachable guards at the tape/driver boundary:
- 11, the tape's "a vector reduction of more rows than two" bail: check_vector_reduce_shape_rows makes one or two
  rows, the last a scalar's, so the loop always ends with a scalar.
- 14, the driver's `operation->row >= rows_made` refusal: the tape asks row 1 only after row 0 gave a vector, which
  only two rows do. It keeps `rows[operation->row]` within its two entries for any request.
