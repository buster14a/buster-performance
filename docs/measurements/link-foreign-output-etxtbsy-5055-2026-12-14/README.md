# link-foreign's output still open for writing after its exit (buster#5055), 2026-12-14

The merge queue dropped candidates for `test-foreign`'s check "foreign command
driver: a link on the command's threads runs: .../fdriver_threads_5" in runs
48974167117 (2026-12-12, candidates 4 and 16) and 49228482519 (2026-12-14,
candidate 5, buster#5047). All three ran a non-sanitizer build (`BUSTER_SANITIZER:
none`), the only kind that kept the output's mapping. In each, the link exited 0
with the expected thread count, the program's later byte comparison with the
one-lane link passed, and only the run of the just-written program failed.

Cause: a terminal link on several lanes of an output of 4 MB or more left the
output's `MAP_SHARED` writable mapping to its process's exit (#4273,
`keep_mapping` in `executable_impl.c`). The mapping's reference to the file,
opened `O_RDWR`, keeps the output open for writing, so an exec of it fails with
`ETXTBSY`, until the address space is torn down. Whoever drops the last
reference to the address space does that teardown, which can be after the
parent's `waitpid` has returned. A reader of the process's `/proc/PID/stat` is
one such holder (`do_task_stat` holds `get_task_mm`'s reference for its read).

Host: a Claude Code cloud container, 4 CPUs (Intel Xeon, 4 cores in sysfs, so
the large fixture's link runs on 3 lanes), Linux 6.18.44, Develop builds:

| Name | Tree | SHA-256 |
| --- | --- | --- |
| `compiler-main` | buster main `4ac46fd19` | `6ae481964292d58f2c2cd8b40c0bff2ed9ed9104728cc090a274af7a6d24548d` |
| `compiler-fixed` | the fix's writer with an earlier form of the tests | not kept |
| `compiler-fixed3` | the PR's commits on `4ac46fd19`, `d79b961b` | `f62397cbefd46f459fc91bb8d5c79363d5b030564a73b0788f711ca2e46badbc` |
| `compiler-tsan` | `d79b961b`, `BUSTER_SANITIZER=thread` | `c2fb01d878859e705f9a15dec0cc9cc460d48988a1abc242133a8b0503fe8573` |

The PR's head, `f05dd811`, has the same changes rebased onto main `b9372da4`;
its test lines differ from `d79b961b`'s only in joined line breaks.

`compiler-fixed` and `compiler-fixed3` have the same writer, `executable_impl.c`,
`executable.c` and `foreign_driver.c`; only the tests differ. No time here is a
performance claim.

## Files

- `probe/held.c`: exec a file while this process holds it `O_RDWR`, then while
  it holds only a `MAP_SHARED` writable mapping (descriptor closed), then after
  `munmap`. Result: `ETXTBSY`, `ETXTBSY`, ran (status 0x2a00).
- `probe/teardown_probe.c`: times `waitpid` against a child that exits with
  1 GB of touched memory and 0 to 8 parked threads. On this kernel the teardown
  is inside the wait at every thread count (38-58 ms for 1 GB), so lane.c's
  note of a kworker teardown for 6 or more threads (a 9700X measurement) does
  not hold here.
- `probe/etxtbsy_probe.c`: a child maps a file `MAP_SHARED` writable, closes
  the descriptor, starts K threads and exits; the parent execs the file at
  once. 0 `ETXTBSY` in 2,000 to 3,000 rounds for K = 0 to 16, with and without
  two whole-system `/proc` scanners (`scan.sh`, `run_scan.sh`). A system-wide
  scan rarely reads one process at the moment of its exit.
- `repro/repro.c`: way 5's link and run in a loop: `link-foreign -o OUT
  fdriver_large.o` (no `--lanes`), wait, spawn `OUT` at once. It records every
  outcome by spawn error or wait status, and on a failure retries the exec
  every 50 us to time how long the error lasts. `REPRO_WATCH=1` adds a thread
  that reads the linker's `/proc/PID/stat` for its whole life.
  `repro/fdriver_large.S` is the driver test's large fixture (6 MB of
  `.rodata`).
- `probe/exit_stop.c`: runs `link-foreign` traced and stops it at
  `PTRACE_EVENT_EXIT`, before its address space goes, and execs the output
  there. The new test check `foreign_driver_test_link_traced` does the same.

## Results

| Binary | Rounds | Output | `/proc` reader | Ran 42 | `ETXTBSY` | Error lasted | Log |
| --- | ---: | --- | --- | ---: | ---: | --- | --- |
| main | 2,000 | new each round | none | 2,000 | 0 | | not kept |
| main | 1,000 | new | none, 4 busy loops | 1,000 | 0 | | not kept |
| main | 1,000 | new | 2 system scanners, 4 busy loops | 1,000 | 0 | | not kept |
| main | 1,000 | new | 1 on the linker | 994 | 6 | 0.6-3.0 ms | not kept |
| main | 5,000 | new | 1 on the linker | 4,963 | 37 | 0.505-3.566 ms, mean 1.393 | `repro/base-5000.log` |
| main | 3,000 | rewritten in place | 1 on the linker | 2,992 | 8 | up to 3.338 ms | not kept |
| main | 3,000 | rewritten in place | 1 on the linker, beside a sanitizer build | 2,997 | 3 | 0.633, 0.644, 9.049 ms | `repro/inplace-main.log` |
| main, `--lanes=1` | 1,000 | new | 1 on the linker | 1,000 | 0 | | `repro/one-lane-main.log` |
| `compiler-fixed` | 5,000 | new | 1 on the linker | 5,000 | 0 | | `repro/fixed-5000.log` |
| `compiler-fixed3` | 5,000 | new | 1 on the linker, beside a sanitizer build | 5,000 | 0 | | `repro/fixed-final-5000.log` |
| `compiler-fixed3` | 3,000 | rewritten in place | 1 on the linker, beside a sanitizer build | 3,000 | 0 | | `repro/inplace-fixed.log` |

The one-lane link writes its output with `pwritev` and closes it: no
mapping, no `ETXTBSY`. The commands, from `repro/` with the fixture assembled
by `cc -c -fPIC fdriver_large.S -o fdriver_large.o`:

```sh
REPRO_WATCH=1 ./repro COMPILER fdriver_large.o out/t 5000 1            # new output each round
REPRO_WATCH=1 ./repro COMPILER fdriver_large.o out/t 3000 0            # rewritten in place
REPRO_WATCH=1 ./repro COMPILER fdriver_large.o out/t 1000 1 --lanes=1  # one lane
```

At the exit stop (`probe/exit_stop.c`, 3 links each): main's output fails with
`ETXTBSY` every time, the fixed one runs (status 0x2a00).

`test-foreign --cross-check` with the PR's tests and main's writer
(`logs/foreign-tests-on-main-writer*.log`): three of three runs failed exactly
one check, "a link on the command's threads runs from the command's exit, its
output closed: .../fdriver_threads_5: spawn error 26 (Text file busy)". With the
fix (`logs/foreign-fixed-*.log`, and `logs/foreign-final.log` from
`compiler-fixed3`) every run passed, `foreign command driver: 10763 checks, 0
failures`; so did `compiler-tsan`'s (106 s). So did a MemorySanitizer build of the same tree (68 s, no report) and an
AddressSanitizer build of the PR's later head `712198a9` (73 s, 10773 driver
checks with main's newer ones, 0 failures; there the exit check runs
untraced).

`ci/queue-failures.txt` has the three failed jobs' lines: each was draw item
`n3` (no sanitizer, shard 3); the link's thread count check passed and only
the run failed. Both native jobs built the compiler statically (`static:
TRUE`), where the driver test's `LD_PRELOAD` counter sees nothing, so a check
from a preloaded library's destructor would not have run there; the vector
job's log doesn't say, as it took a product another job built. Hence the
test's exit check stops the command with ptrace instead.
