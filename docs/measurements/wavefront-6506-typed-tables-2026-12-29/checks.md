# Object identity and diagnostics

The scope is the [pinned candidate](https://github.com/buster14a/buster/tree/5ee58bdf08ddb3f89b95ab3cfe75473d46cdc5a4) compared with [its parent](https://github.com/buster14a/buster/tree/1c0dde194b39256dc6b379df161d38f92b5c9aca). The final three changes after `05cafac54` affect test fixtures, the known-diagnostic list and the internal parity test. They leave the production compiler unchanged.

## Release drivers

* The vector build passed its ISA and QEMU checks. The first self gate reported two newly correct semantic cells on each driver. Both used an array typedef in function result position, `A @` and `const A @`. [Removing those two stale allowances](https://github.com/buster14a/buster/commit/dfdf43070) made rejection mandatory. The rerun with the original build passed all remaining standard gates, including the sanitizers. The two 23,176-cell reports showed zero new failures and zero changed failure categories. They still list 6,569 and 6,599 expected failures.
* The vector object inventory had 1,856 units, including 260 value fixtures. The pre- and post-change drivers produced identical complete relocatable objects for all 1,856 at `-O0` and all 1,856 at `-O2`. All five RAD unity builds and eight official tests passed for both drivers. The three calling-convention comparisons found no unexpected differences. These tests are separate from the [counting run](work/objects.sha256), which checked the three RAD units and a sorted manifest of 1,591 control objects against the parent.
* The AVX2 build and QEMU controls passed. Two concurrent self runs exceeded the Windows-type fixture's 120-second build limit. [The failing run](receipts/cv3.log) identifies the affected compiler build. [The isolated fixture](receipts/cv3-target.log) passed with `BUSTER_WF_HOST_TIER=v3`. The [remaining object and optimization gates](receipts/cv3-remaining.log) passed, including the 1,856 comparisons per driver. The [sanitizers and final gates](receipts/cv3-san.log) passed in a separate invocation. These are split results. The self run has no uninterrupted AVX2 pass.
* With the updated parity test, `buster-wf --test` reported nine texts at four tile targets, 18,784 names and 98 phrases. Signature slots may move. Comparing live words in both representations exposed a [deliberate pointer-to-integer substitution](prototypes/qmutant.patch) on `g11`, text 8 at the default tile size. The binding, arity and mask were unchanged. The reported first parameter words were `100017` and `2` in hex.

Object identity is a regression test on these inputs. Some separate fixtures expose incorrect behavior already on the parent. The candidate corrects widened integer OR, the spelling of deferred `_Atomic` parameters and a split `_Pragma`. For the [pipe control](checks/pipe.sh), the reference was a serial translation of the same unit. The parent pipeline differed 18 times and refused 68 times over targets 4 through 640. The candidate pipeline matched serial output at all 637 targets. Among targets 250 through 640, the parent differences were at 254–256 and 308–310, with refusals at 540–555 and 577–580.

## Review controls

[The fixture runner](checks/reviews.sh) takes the same 18 deferred-worklist cases as the gate. It compares default and 256-token targets for both release drivers, and compares parent and candidate objects. Path selection is observed separately in a [traced diagnostic build](prototypes/controlcert.patch).

* [#6564](https://github.com/buster14a/buster/pull/6564#issuecomment-8131539783) asked for the incremental refresh after emission starts. The new block-scope asm label appears without a file-scope asm name on a deferred definition. Its body then names two ordinary functions. The trace saw three symbols appended, with two after the untagged symbol. At 64 and 65 definitions the ascending cursor was 0 and the descending cursor was respectively 63 and 64. With `DROP_REFRESH` both `dw_b` and `dw_g` were undefined in all four cases. At 63 the trace saw no refresh and the mutant object was identical. The initial file-scope asm and hidden-symbol cases still have their own controls.
* [#6540](https://github.com/buster14a/buster/pull/6540#issuecomment-8106581973) asked for executed results from cached prefixes. `decl_phrase.c` includes direct and address-taken calls for integer and floating results. Both runs displaced and then relearned a matching prefix. The trace saw hits at the void, 16-, 17- and 31-token cases. The 32-token case fell back. The normal value fixture compares executed results with Clang.
* [The queue control](checks/traces.sh) saw `dw_edge` accepted at 31 tokens and `dw_long` left to the ordinary reader. `dw_plain` and `dw_ptr` materialized while still queued with masks 37 and 1. `dw_set` materialized after movement to the body store. `dw_dead` never did. The real RAD cases only materialized after movement. This distinction would be missed by a positive corpus test alone.
* Dropping the data comparison made changed identifiers with duplicate names or an incomplete type look equal. Dropping the kind comparison admitted a changed declarator with matching payload. With both checks present, Clang and the candidate rejected all three examples.

## Limitations visible in the controls

The [constraint file](checks/constraints.txt) contains 140 snippets. The [runner](checks/constraints.sh) tests each twice for unity selection, twice for the driver level and three times for tile target, for 1,680 comparisons against Clang.

| Clang | Parent | Candidate | Comparisons |
| --- | --- | --- | ---: |
| Accept | Accept | Accept, identical object | 588 |
| Reject | Reject | Reject | 399 |
| Reject | Accept | Reject | 609 |
| Reject | Accept | Accept, identical object | 84 |

The last row comes from seven snippets repeated in all twelve configurations. `bad_param`, `bad_return` and `bad_last` exercise conflicting declarations. `unused` repeats a parameter name in a prototype. `record5` has a negative member bound. `negative` and `rank` have invalid array designators. These are limitations of the measured pair. Subsequent upstream work on [redeclarations](https://github.com/buster14a/buster/pull/6665) changes that baseline. Recheck them when integrating, along with [#6491](https://github.com/buster14a/buster/issues/6491), [#6494](https://github.com/buster14a/buster/issues/6494) and [#6495](https://github.com/buster14a/buster/issues/6495).

The [batch controls](checks/batch-enums.sh) covered the 4,096-name dirty-log transition. At 64 enum units a reverse pass restored 63 preambles with 30 sticky hits. The record and prototype experiments observed 31 restores and seven sticky hits in 32 units, and 63 restores and 31 sticky hits in 64 units, respectively. A [32-unit pragma control](checks/batch-pragmas.sh) compared serial, pooled, header-cache and pipelined results.

The [grid](checks/grid.txt) includes 2,246 cases from 13 generators. All 22,460 parent and candidate object comparisons passed across [buster-cc](receipts/grid-cc.tsv) and [buster-opt](receipts/grid-opt.tsv). Each row covers five tile settings. Both default objects also matched the Clang result in all 4,492 driver cases. See the [complete diagnostic ledger](receipts/constraints.tsv) and [review traces](receipts/reviews.log) for the other controls.
