# Generated-program quality portfolio producer (#2039)

Original C fixtures and the bounded capture driver for
[buster #2039](https://github.com/buster14a/buster/issues/2039). Compile
`capture.c` with C17, `-D_GNU_SOURCE`, the consuming revision's
`tools/performance` include directory, and `-lm`. The consumer owns the
frozen plan and the BMF and ELF readers. This directory also includes the
shared fixture driver, relative link padding, and SQLite reset driver.

The consumer's [portfolio guide](https://github.com/buster14a/buster/blob/codex/2039-program-quality-delivery/docs/performance/program-quality.md)
describes the command, external source pins, acceptance criteria, replay,
and raw evidence layout. This revision replaces the unavailable producer
pin recorded in Buster commit `556b4b4b59b73e94ecfb4baf3229567d18e6aa06`.
The original work in this directory is licensed under Apache-2.0 with the
LLVM exception. Lua, SQLite, and their external workload inputs are supplied
at execution time from their independently pinned sources.

The synthetic control adds the `--helper-forms=atomic-access` override to
the candidate's helper case. Its output must still match Clang's before the
case is timed. The override and helper count are part of the sealed report.
`--diagnostic` marks a replay as imported. The parser and link-order
self-test runs with `capture --self-test`.

No native 9700X measurements accompany this pin. The published capture
ceiling is a configured limit, with actual elapsed time and completion
accounted for in each attempt.
