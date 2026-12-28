# Waiting for the linker daemon

[PR #6663](https://github.com/buster14a/buster/pull/6663) changes the test at
[44bb2129a8](https://github.com/buster14a/buster/commit/44bb2129a8c5a9589d8f3a08006c0494b9ba4e73).
The linker itself comes from [5f6794715e](https://github.com/buster14a/buster/tree/5f6794715e).
On the local EPYC guest with Clang 23.1.4, use the normal Release build of
`buster-ld` and the daemon correctness block in
`src/buster/tools/ci/correctness.tests`, including `--client`. The guest
couldn't mount ramfs. Hosted CI gives the unsanitized test a ramfs.

## A socket exists before the daemon can serve a link

The [initial failure](https://github.com/buster14a/buster/actions/runs/52275126455/job/161661885682)
and the [same revision on retry](https://github.com/buster14a/buster/actions/runs/52275126455/job/161666676164)
show intermittent behavior. The logs cannot establish the exact scheduling on the runner.

[slow-listen.c](slow-listen.c) wraps `listen` in the linker's Release link.
A file produced by the previous test identifies the one-entry daemon. It
waits at most 250 sleeps of 1 ms for the first output before listening.
The original test created `version-kept` while the socket was only bound.
The first link ran locally, and the next link rewrote the output.

- [Unmodified base](daemon-base.log) passed all 1,702 checks.
- [Base with delayed listen](daemon-delay-before.log) failed just the
  warmed link check for `-v`.
- [Revised test with the same delay](daemon-final-delayed.log), [Release](daemon-final-normal.log)
  and [the address sanitizer build](daemon-final-san.log) each passed all 1,702 checks.
  The latter used `BUSTER_SANITIZER=address BUSTER_SANITIZER_OPTIMIZATION=1`
  with `./build.sh --config Release --target buster-ld`.

To reproduce the delayed build, set `record` to this directory's absolute
path. From `build/cmake/native` of the base's Release build, run

```sh
clang -O2 -c "$record/slow-listen.c" -o slow-listen.o
clang -static -Wl,--wrap=__register_frame_info,--wrap=__deregister_frame_info -fuse-ld=lld \
  -Wl,-O0 -Wl,-z,max-page-size=0x200000 -Wl,--symbol-ordering-file=ld-start-order.symbols \
  -Wl,--no-warn-symbol-ordering -Wl,-e,buster_ld_entry \
  CMakeFiles/buster-ld.dir/Release/src/buster/app/ld.c.o slow-listen.o \
  -Wl,--wrap=listen -o ld-delayed -lm -ldl
```

Pass the delayed executable to the daemon test and point the thin client's
sibling `buster-ld` at that same binary. Use the same binaries for both versions.

## A listener accepts a ping but never answers

[stall-test.c](stall-test.c) calls the revised startup function once.
A stand-in daemon drops the first two requests after one second each, then
accepts the third and stays silent. The client runs the actual `buster-ld --ping`.
The [result](stall-test.log) shows one 30-second limit across all three attempts.
The test failed startup after 30.0026 seconds, reaped both children and removed
the socket. This slow control runs separately from the correctness block.

From the review checkout, run

```sh
clang -std=c17 -O2 -Wall -Wextra -Werror -Isrc -I. "$record/stall-test.c" -o build/stall-test
timeout 35s build/stall-test "$PWD/build/buster-ld"
```
