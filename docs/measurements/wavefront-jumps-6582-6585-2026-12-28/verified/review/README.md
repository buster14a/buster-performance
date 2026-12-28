# B1 allocation choices, capture retries and recovery

For [review 8154045622](https://github.com/buster14a/buster/pull/6688#issuecomment-8154045622)
on 2702e2b9a6bc69fe68cee5521e3070c0fcb6c6a0. These are correctness
comparisons on Cloud and minipc-1, with Clang 23.1.4 and the repository's
vector build flags. No elapsed time or throughput is inferred.

## Revisions

| Pair | Parent | With this PR |
| --- | --- | --- |
| Submitted | 100934651f685136b7fdc3593431f3b2d56f5768 | 2702e2b9a6bc69fe68cee5521e3070c0fcb6c6a0 |
| Recovery | f04202cb9ef6d371f54e9a7c89be0f4a80e4393d | tree ab1165fdd09467dd2e1576dd922c4f09f1c3c89a |
| Adjacent work | tree 70070ab0300093661f15feaf0a0525215b167554 | tree 85392341aca0f480e4054f7f083a9b9abfa90afc |

The minipc recovery binaries use cbd94919bc6c3c879a959bff64c38403e7db37e9
(#6678) and its merge tree 84814ae1ea82df8e524094357aea51c122074b9b.
f04202cb9 adds the GCC harness. It changes no compiler source. The same
observation patches applied on both, and their traces matched byte for byte.

For the last pair, start with f04202cb9, apply each branch's diff against
its merge base with f04202cb9 using three-way application, in this order.

* #6665 at 2b6d8a96a67aacb0c8fcb442ecb89dc01ddb257d
* #6681 at 333fd72b1114d59bdc45f5c965668243f8daf5e5
* #6687 at 28e5916ce1e93f7e075788ee102e3f60c910593c

Keep #6202's six extra prototype cases and #6687's removal of the final
two #5564 rows from sema/known-opt.tsv. This is the third parent.
Apply the submitted diff to it. Keep WfRoStrPool ro_str followed by
WfJumpFacts jumps at the end of WfEngine before the C++ guard.
The lower module owns lower_walk_body.c, lower_jumps.c, lower_entity.h,
lower_entity.c on its final line in that order. No other conflicts.
The tree identifiers describe local test integrations, not pushed merges.

## Ten individual B1 decisions

Compile review-select.c with `buster-opt -O2 --opt-report --opt-verify -c`
and link to review-main.c, compiled separately at -O0 by Clang. Repeat after
inserting 0 through 63 empty statements immediately inside each function's
opening brace to cover every bit of a 64-token word. Only the body braces
start in column zero. Run every binary under `ulimit -s 256` (KiB). The
four repeated cases request 8 KiB each time, 2,048 times (16 MiB per case).
The harness checks the eleven individual results. GCC and Clang at -O0
and -O2 return the same results.

| Function | Old and new permission to allocate until return | Reason |
| --- | --- | --- |
| nested | no | A loop encloses an if and a plain block. |
| do_if | no | The if is inside the repeating do body. |
| forward | yes, yes | A forward exit over the first block precedes the second allocation. |
| indirect | no | After leaving the VLA scope, goto * can re-enter it. |
| direct | no | An earlier label has a later direct jump. |
| sibling | yes | A completed loop is outside the following if. |
| whole | no | sizeof((a)) uses the array. |
| element | yes | sizeof(a[0]) uses one element. |
| address | no | Taking &(a) uses the array. |

To check individual decisions at the recovery revision,
apply observe-v-parent.patch or observe-v-candidate.patch with `patch -p1`
in separate source copies and rebuild buster-opt with the same flags.
The patches add diagnostic output only. Each choice line in choices.txt
and select.trace gives identifier, declaration token, exclusive body end
and permission (1 for yes). Every patched object matched the corresponding
unmodified one. All 640 decisions, the complete --opt-report (including
the seventh refusal in retry), object bytes within each pair, and all 384
unmodified executions matched per host. review-results.tsv gives offset,
SHA-256 of each pair's identical object in table order, then SHA-256 of
the identical ten choice lines. The two hosts' TSV and receipts match.
clang-0.txt gives the program output. The single access through p reads
a field always initialized to the same constant on every visit.

## One scan, three placements

In select.trace, retry first references future, then has a list at token
37, defines future, initializes a second list at 59 and jumps back from
92. The first list cannot repeat. The second can. B1 reads this far and
refuses the inline assembly. On the two ordinary-reader passes through
that same capture, the read number advances and the immutable origins are
reused. Generation 10 builds them once. Each read starts with no placed
labels and zero back edge, tests 37 false, places future, then tests 59
true. No earlier placement leaks across readers, including when a name
slot is valid in a different label table.

review-multi.c checks the same pattern while a later function fails on
a jump into a VLA scope. During recovery, reset 3 in multi.trace is followed
by the same address AND the same 104-token end. It starts generation 4
at reading 1 with no placement. review-edited.c forces two independent
diagnostics and recovery inside the function that falls back. All eleven
resets in edited.trace reuse the previous address. None reuses the facts.
The untouched compiler emits the exact two lines 21 and 22 in order.
Both drivers' complete diagnostic streams, refusal status 1 and absence
of output agree within both integrated pairs. The ordinary driver has
no --opt-report preface. See also ../recovery for the broader matrix.

## Integration

With the three adjacent heads together, both hosts passed buster-wf --test
and the errors fixture (2,943 required rejections, 716 accepted units).
The ordinary function reader, B1 capture and always_inline expansion
retain the parameter-list scope. The expansion saves and restores the
caller's jump limit. Neither the object rewind nor the unevaluated-expression
checks are removed. review-joint.c combines an inline parameter enumerator,
a back edge over a named aggregate, unexecuted local string storage and
a fallback. It returns 0 with all four Wavefront builds in the third pair
and with GCC and Clang at both levels. review-joint.log gives hashes and
the single fallback per opt build.

For each of the five values fixtures in review-fixtures.tsv, compile
NAME_main.c with Clang -std=gnu17 -O0. Compile NAME.c with Clang at -O0
and both drivers from both third-pair trees. Use -std=gnu17 -w, and
-O2 --opt-report --opt-verify on buster-opt. Link and run each separately
with the same caller. All printed output matched Clang, and object bytes
and complete reports matched between the two revisions. Columns are
fixture, driver, object SHA-256, output SHA-256 and report line count.
Both hosts gave identical tables.

## Sensitivity checks on minipc-1

Only isolated copies of the observed recovery build were modified. No
mutation is in the PR. minipc/mutations.log records the comparisons.

1. In wf_jump_begin omit clearing placed and back on reuse. Both ordinary
   reads then report a spurious crossing at 37. The object comparison
   detects the extra copy, even with no change in refusal count.
2. In wf_b1_vla_uses initialize back to 0 instead of the last computed
   goto, and drop the enclosing repeats[bd - 1] term. The individual
   decisions flip for nested, do_if and indirect. Their three fallback
   reports disappear. The affected mutant was only compiled.
3. In wf_opt_reset_unit_cold omit clearing jumps.stored. After reset 3 in
   review-multi the same address now incorrectly continues at reading 4.
   To make this an observable wrong result, generate the files with
   ../../batch.c. Compile f001.c and then f000.c in the same invocation
   with `buster-opt -w -O2 -std=gnu17 -c f001.c f000.c`. The two bodies
   have equal ends, but the first branches forward and the second back.
   Link both objects with minipc/caller.c and GCC -O0. The untouched
   logic returns 0. The stale capture changes f000.o and the caller
   returns 1. Both batch traces are included.
