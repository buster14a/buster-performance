# C compatibility checks after the rotation query merge

## Library signatures

The [current integration](https://github.com/buster14a/buster/commit/0c3e11eeeab64d338094c588ba996ef9f9cd4642) combines #6893, #6905 and #6914 with main at 2b43a623b. All 15 names and their value checks are present. I compiled the library fixture with each driver in GNU17, adding `-O2 --opt-strict --opt-verify` for the optimizer, linked with the fixture harness, libm and libatomic, and [compared](library/math-current-execution.log) [C](library/cc.out) and [optimizer](library/opt.out) output with [Clang 23.1.4](library/expected).

The [main module report](library/main-current-modules.log) and [combined module report](library/math-current-modules.log) were byte-identical. Both have five findings in `modules check buster-wf wf_opt_b1_test` with local libclang 22 and its matching resource headers. That comparison covers only those two programs. Issues #6888 and #6889 remain separate from library support. This test is local and supplies no hardware qualification.

## Variadic paste correction

For #6836 compile [paste.c](comma/paste.c) in C17 and GNU17. The [first two cases separately](comma/paste-individual-before.log) show the four-byte array and the rejected duplicate on 79c4aa59a. In the [combined control](comma/paste-before.log), GCC and Clang produced 8, 8 and 16 bytes. [12906e49a](https://github.com/buster14a/buster/commit/12906e49a5fa80edbb016a8e53c7672a684dce56) removes the predicate so that the PR changes only tests and documentation. [All four compilers in both modes](comma/paste-after.log) produced the same arrays. The [value fixtures](comma/comma-after.log) compare the printed values, spacing and checksums from both Buster drivers to Clang and also check the emitted array elements.

## GNU line markers

[The #6851 correction](https://github.com/buster14a/buster/commit/a2854172984e05a08a3fbfe432398f950e19db1a) treats a system marker as a system diagnostic context. The [original](markers/deep-before.log) and [updated](markers/deep-after.log) results use the [system marker](markers/header.c), [1,000-level input](markers/deep.c) and [harness](markers/deep-main.c). The four-digit spelling already worked. The token length now counts all digits too.

For [five contexts](markers/marker-compare.log), insert the indicated directive after the first line of header.c. Compile with `-std=c17` and add `-Werror=extra-tokens` for Clang. A GNU marker without flag 3 resumes user diagnostics. An ordinary #line preserves system classification. [Sibling headers](markers/slot-test.log) had timestamps in 2000 and 2020 and the third user header was required to diagnose extra tokens. The [driver fixtures](markers/run-marker.log) passed.

## Operator controls

[Source](operators/verify-ops.c), [harness](operators/verify-ops-main.c) and [disassembly excerpts](operators/verify-ops.log). Without a define, #6784 compares a quiet NaN and records FE_INVALID. With `-DSHIFT`, #6819 shifts four signed lanes by one bit. The optimizer ran with strict verification. Both drivers and Clang returned the same results. [After #6789](operators/reverse-after.log) both drivers on #6791 preserved [eight query answers and two negative controls](operators/combined-names.c) and matched Clang for bit reversal.
