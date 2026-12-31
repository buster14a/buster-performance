# C compatibility integration on 31 December 2026

[Rehearsal 7dc0022a9](https://github.com/buster14a/buster/commit/7dc0022a9503da43e1fa8f89789e40848c1dc611) combines the following source heads with the #7000 merge. The tree already includes the rotation query change that subsequently landed in #6789. It also contains the aligned binding repair for #6828, both #6761 tail checks for #6762, and the shared selector with the Boolean width change. This is a local integration test. Every PR remains separate for review and qualification.

| PR | Included source head |
| --- | --- |
| [#6789](https://github.com/buster14a/buster/pull/6789) | [`a975291aa148234577fe2793a3c6efcc61d3974a`](https://github.com/buster14a/buster/commit/a975291aa148234577fe2793a3c6efcc61d3974a) |
| [#6776](https://github.com/buster14a/buster/pull/6776) | [`5b55c5f9150ac71009f5c7e1645e49760cabf835`](https://github.com/buster14a/buster/commit/5b55c5f9150ac71009f5c7e1645e49760cabf835) |
| [#6828](https://github.com/buster14a/buster/pull/6828) | [`431b012784b92ea398fb2ab95c580622b5ab0a46`](https://github.com/buster14a/buster/commit/431b012784b92ea398fb2ab95c580622b5ab0a46) |
| [#6762](https://github.com/buster14a/buster/pull/6762) | [`2ef987a1a1d0151e177078ed320801b2ff957edd`](https://github.com/buster14a/buster/commit/2ef987a1a1d0151e177078ed320801b2ff957edd) |
| [#6794](https://github.com/buster14a/buster/pull/6794) | [`b3b54b5af3d07e27f835b9de621c62bb1ecee0c1`](https://github.com/buster14a/buster/commit/b3b54b5af3d07e27f835b9de621c62bb1ecee0c1) |
| [#6816](https://github.com/buster14a/buster/pull/6816) | [`fbad565cff4645c477b131a520c61b99da4ee002`](https://github.com/buster14a/buster/commit/fbad565cff4645c477b131a520c61b99da4ee002) |
| [#6836](https://github.com/buster14a/buster/pull/6836) | [`79c4aa59ab485a82e527684fbe9ee5537cf6ac2f`](https://github.com/buster14a/buster/commit/79c4aa59ab485a82e527684fbe9ee5537cf6ac2f) |
| [#6848](https://github.com/buster14a/buster/pull/6848) | [`92507f8b7484780e028956c68c1274bc53c44be0`](https://github.com/buster14a/buster/commit/92507f8b7484780e028956c68c1274bc53c44be0) |
| [#6903](https://github.com/buster14a/buster/pull/6903) | [`497b0bc760f412044dd6770693aac7970604a961`](https://github.com/buster14a/buster/commit/497b0bc760f412044dd6770693aac7970604a961) |

## Checks

Vector host with the project's Clang 23.1.4 and pinned inputs. The [stages](nonet-gate.log) ran `wf_gates --arch vector` with the indicated `--only` groups. [Build and self](unonet-build.log), [corpus, tile and object checks](unonet-tile.log), [optimizer](unonet-opt.log), [C++ and calls](unonet-cxx.log), [sanitizers](unonet-san.log). The initial logs retain the timeouts. [Self-test retries](nonet-retries.log) use copies of the original driver binaries. The [value run](retrynonet-values.log) includes 317 units, 2,265 refusal rows, 65 tile targets and 39 feature macros. Paths are shortened to CHECKOUT, TMP and LOCAL. These runs do not claim QEMU, independent hosted status or timing.

## Targeted follow-up

* #6762 passed the [conditional fixture](conditional-check.log) in both drivers. For each of `#elifdef` and `#elifndef`, place `KEY extra` after the directive in the eligible arm of a false `#if 0` with KEY defined. The [header controls](warp-system.log) accept the ordinary GNU, warning-suppressed and system-header cases, and require a diagnostic and no object for a strict user header.
* #6794 passed the [vector and v3 syntax checks](check6794.log). The constant cast expects a 32-bit type word. The type lookup returns a WfType whose word supplies that argument.
* #6848 uses the [two-record control](pop-empty.c) and [harness](packed.c) to check a pop without any saved frame. [Results](empty-pop.log) give the two struct sizes as decimal digits. Clang, GCC and each Buster driver preserve the active packing. The reference compilers also warn.
* [The inference controls](../c23-rules/README.md) include the variadic frame and the omitted self-reference cases. [Earlier individual checks](../focused-fixtures.log) cover the unwind typedef and pack labels.

All 16 default groups passed across the staged runs and isolated retries. The value, option and driver fixtures exceeded the five-minute limit while sharing four CPUs. All three passed separately with the same driver binaries. The first sanitizer driver run exceeded 180 seconds. The [isolated sanitizer sequence](isolated-nonet-san.log) passed. The compiler source was unchanged between each timeout and retry.
