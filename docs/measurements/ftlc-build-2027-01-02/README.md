# The build with ftlc (buster#7264), 2027-01-02

[buster#7264](https://github.com/buster14a/buster/pull/7264) lets ftlc 0.6.2 build buster. These are the checks that clang's builds, which ship, are not slower for it.
Base `dd00620d5`, head `6104557cc`.

- `sweep/`: `buster-cc` on the 9700X, `wf_bench --sweep`. Means 1.0006 (sqlite3.c) and 0.9999 (shell.c), slowest placement 1.0062.
- `build-times/`: `wf_bench --build-times` on the 9700X. All seven builds within 1%.
- `same-code.txt`: with clang 23.1.4, `buster-opt`, `buster-cxx`, `buster-ld` and `buster-ldc` are the same files; `buster-cc` isn't.
