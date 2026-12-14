# Fixed short instruction forms in the x86 disassembler

The candidate materializes complete fixed one- and two-byte instructions during initialization using the proposed lane decoder from buster14a/buster@07bfd1a5972461452d81582a5819ee06aeace958. A matching record can be copied directly. FWAIT requires a third byte to distinguish some x87 forms, so the table excludes it. The 65,536 decoded-record slots also add initialization work. [Base work in #3451](https://github.com/buster14a/buster/issues/3451#issuecomment-7222721667)

On the Ryzen 7 9700X, a single-instruction call takes 70.867 ns per instruction with the table. The original scalar route takes 31.693 ns. At four instructions the table takes nearly twice the original scalar time. The per-size replacement gate remains open.

| Instructions per call | Original scalar, ns/insn | Lane decoder, ns/insn | Lane decoder plus short forms, ns/insn |
| ---: | ---: | ---: | ---: |
| 1 | 31.693 | 100.230 | 70.867 |
| 2 | 21.584 | 49.539 | 45.770 |
| 4 | 13.527 | 26.487 | 26.149 |
| 8 | 9.261 | 13.912 | 14.494 |
| 16 | 8.671 | 7.912 | 7.977 |
| 64 | 7.759 | 7.995 | 7.740 |
| 256 | 7.562 | 7.531 | 7.732 |

Each entry is the median across three runs of the 21-pass synthetic compiler stream, pinned to core 2 under the shared lock. Initialization is excluded from decode timing. The initial benchmark headers report their original size metric, which omits the experimental fixed-record array. The raw logs include initialization time and hardware counters.

The differential fixture checks all byte strings of length zero through two and 200,000 generated strings of length three through 64. It checks capacities zero through three for each string, including returned count, consumed bytes, status, and the entire returned decoded records. The two serialized outputs have SHA-256 `b6c895df8d78b3132527d8ff8a5759f323c337e8e987213e9491c38d93b3f72f`. The unrevised FWAIT table produced a different output.

`runfixed` gives the exact shifts in run order, build command and shared-host baseline location. `mini.c` drives the published lane decoder and its benchmark. `short2.patch` is the candidate relative to the revision above. Run the driver inside the shared exclusive lock after placing these files in its working directory. [Measurements](results)

## REX register forms and trailing fields

The REX implementation bakes complete register-direct encodings after a REX prefix. It excludes FWAIT when later bytes can extend the instruction. The trailing-field implementation also bakes byte shuffles for ordinary integer ModRM forms carrying displacement or immediate bytes, plus near call and jump displacements. Unknown forms return to the shared lane decoder. The baked arrays increase table storage. The benchmark’s original printed table-byte counter omits these experimental arrays.

Both candidates reproduced all 1,063,172 original differential outputs. The REX candidate also matched 786,432 combinations of register-direct inputs with varied trailing bytes. The trailing-field candidate matched 2,715,648 targeted cases including truncated inputs, positive and negative displacements, and immediates. Each comparison hashes complete records, offsets, counts, consumption and status. The 9700X ran the project’s 21-pass compiler stream benchmark three times per size and implementation under the exclusive lock.

| Candidate | Instructions per call | Scalar ns/instruction | Existing vector | Candidate |
| --- | ---: | ---: | ---: | ---: |
| rex | 1 | 31.577 | 100.729 | 54.649 |
| rex | 2 | 22.026 | 51.599 | 41.122 |
| rex | 4 | 13.548 | 26.521 | 25.832 |
| rex | 8 | 9.297 | 14.394 | 14.624 |
| rex | 16 | 8.682 | 8.115 | 8.239 |
| rex | 64 | 7.814 | 7.936 | 7.710 |
| rex | 256 | 7.514 | 7.489 | 7.524 |
| recipe | 1 | 31.618 | 97.569 | 27.040 |
| recipe | 2 | 22.194 | 49.505 | 22.218 |
| recipe | 4 | 13.579 | 25.955 | 16.084 |
| recipe | 8 | 9.251 | 13.549 | 12.489 |
| recipe | 16 | 8.607 | 7.830 | 8.507 |
| recipe | 64 | 7.805 | 7.991 | 7.279 |
| recipe | 256 | 7.517 | 7.267 | 6.929 |

The trailing-field variant improved the singleton from 97.569 ns in the existing vector implementation to 27.040 ns, below scalar’s 31.618 ns. It still missed scalar at two, four and eight instructions. [Source, exact samples and differential receipts](register-and-trailing-forms.tar.xz)

## Testing segment overrides on address-size-limited forms

The existing negative test on decoder branch `07bfd1a59` exercised zero instructions and failed its minimum-coverage assertion. Of the 520 catalogue form numbers marked as unable to accept an extra address-size prefix, 116 are unsegmented and none of those 116 passes the decoder's supported-form filter. Each of the three segment-override groups contains 40 supported row numbers. Enumerating encoded form numbers and preserving their segment override exercises 1,323, 1,306 and 1,300 encodings with seeds 1, 919 and 2161. The unmodified decoder passed all three runs. An intentional change accepting the extra prefix failed every one of the first seed’s 1,323 cases. GNU objdump and reassembly agreed on 13,319 catalogue and 10,001 generated instructions. [Test change, coverage census and complete native summaries](segmented-address-test.tar.xz)

## Indexed addresses and SIMD operand extraction

The address-table trial covers ordinary SIB addressing and complete escaped register forms with a mandatory prefix. Its statuses, lengths and full decoded records matched the earlier decoder for 9,498,624 additional indexed-address and escaped cases. The next implementation uses SIMD multishift to extract register numbers, vector source registers and decorations from VEX and EVEX encodings. The register trial handles register-direct operands. The memory trial also handles plain base/index addressing with the catalogue’s displacement scale. Both passed 2,605,824 differential cases derived from vector catalogue instructions, including malformed prefixes and truncation. GNU objdump and reassembly confirmed 13,319 catalogue instructions and 10,001 generated instructions on each variant.

The following counts use three independent medians at calls of 1, 2, 4, 8, 16, 64 and 256 instructions. The existing scalar implementation was measured in each comparison. Units for singleton calls are ns per instruction.

| Candidate | Stream | Sizes at parity or better | Scalar singleton | Candidate singleton |
| --- | --- | ---: | ---: | ---: |
| address | compiler | 7/7 | 31.568 | 12.378 |
| vreg | compiler | 7/7 | 31.749 | 8.875 |
| vreg | vector | 5/7 | 35.588 | 35.987 |
| vmem | compiler | 7/7 | 31.466 | 8.724 |
| vmem | vector | 7/7 | 35.394 | 17.763 |

Three real Lua text sections also decoded completely in both implementations. The initial address trial missed the single-instruction scalar time on the Lua VM. A census of those misses identifies integer shifts, immediate moves, indexed memory without displacement and two-byte opcodes. Complete real-stream results and the coverage counts appear alongside the sources. The original table-byte counter excludes the experimental arrays. [Patches, measurements and independent checks](indexed-addresses-and-vector-operands.tar.xz)

## Packing operand templates and indexing escaped integer forms

The first integer-operand compiler grew from 198,496,800 to 217,424,864 executable bytes. Sharing identical 64-ModRM pages and recording eight-byte templates with shared shuffle controls reduced the image to 202,757,792 bytes. The smaller image decoded and printed all three Lua sections identically and passed the baked-table checks. On the captured sections, MOVZX, conditional branches and SETcc accounted for many remaining visits to the full lane decoder.

Adding unprefixed 0F integer and common SIMD forms to the indexed operand decoder reached parity or faster in all 55 initial stream/size comparisons. The 9700X test alternated binary order over three processes at sizes 1, 2, 3, 4, 8, 16, 32, 64, 128, 256 and 1,024. Times below are ns/instruction. Ratios divide the new decoder by the shipping scalar decoder at the same count. The final escaped candidate includes further tables beyond the smaller image measured above.

| Stream | Scalar singleton | Expanded decoder singleton | Eight-instruction ratio | Largest ratio across 11 sizes |
| --- | ---: | ---: | ---: | ---: |
| compiler | 31.613 | 9.505 | 0.913 | 0.942 |
| vector | 35.438 | 17.675 | 0.515 | 0.536 |
| lvm | 28.070 | 10.950 | 0.832 | 0.832 |
| lcode | 27.491 | 7.900 | 0.805 | 0.913 |
| ltable | 27.030 | 7.309 | 0.672 | 0.765 |

Compared to the complete original lane decoder, all returned instruction bytes, counts, consumed lengths and statuses agreed on 3,342,336 integer cases, 3,342,336 escaped-opcode cases, 2,605,824 vector cases and 9,498,624 indexed-address cases. The native suite passed 113,317 checks. GNU objdump and GNU as agreed on both sets of 13,319 and 10,001 catalogue/generated instructions. The dense small-call gate and final baked-image comparisons are being measured separately. [Source changes, standalone drivers, exact observations and differential receipts](matched-and-escaped-operands.tar.xz)

## Dense call sizes and complete disassembler processes

On the 9700X, the #3680 decoder beat shipping scalar in all 430 stream/size comparisons. Each cell used three paired processes with alternating order. Sizes cover every count from 1 through 64, then 22 counts through 1,024. Ratios use the median of the three paired times per instruction.

| Stream | Sizes won | Median ratio | Slowest ratio |
| --- | ---: | ---: | ---: |
| compiler | 86 | 0.910 | 0.992 |
| vector | 86 | 0.396 | 0.563 |
| lvm | 86 | 0.766 | 0.823 |
| lcode | 86 | 0.878 | 0.916 |
| ltable | 86 | 0.734 | 0.766 |

On complete streams, the decoder and formatter ran separately from process startup. Times are median ns per instruction over three processes with 40 fixed iterations.

| Stream | Scalar decode | Owner branch decode | PR decode | Scalar decode and format | Owner branch decode and format | PR decode and format |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| compiler | 7.509 | 7.412 | 5.007 | 24.408 | 23.602 | 25.123 |
| vector | 26.806 | 9.696 | 9.855 | 47.506 | 28.291 | 31.459 |
| lvm | 8.664 | 7.792 | 6.601 | 19.008 | 17.521 | 16.922 |
| lcode | 6.728 | 7.492 | 6.173 | 17.055 | 17.387 | 16.462 |
| ltable | 7.590 | 7.633 | 5.773 | 17.086 | 16.459 | 15.404 |

The baked executables on the original lane branch and on #3680 produced identical listings for Lua's three complete text sections. The #3680 image is 204,858,744 bytes, up from 198,496,800. Its baked data occupies 15,160,704 bytes and rebuilt identically twice. Seven alternating rounds of six fresh processes used 8.90%, 8.85% and 20.72% more median paired user cycles on lvm, lcode and ltable, respectively, compared with the owner branch. Interning 16-record short pages and 256-record ModRM pages cut the image to 200,658,768 bytes. The smaller image still used 12.2%, 12.6% and 21.4% more cycles than the owner branch in a separate three-binary comparison. Both implementations passed the 113,317 disassembler checks and GNU binutils comparisons.

A separate comparison included the shipping main executable at cc7d4ffb4, the owner-branch executable and the #3680 executable. Each command disassembled a file into /dev/null, pinned to CPU 2 under the machine lock. The values below are median elapsed microseconds and minor faults across 21 fresh processes per cell. The lvm8 input concatenates the complete lvm section eight times.

| Input | Main µs | Main faults | Owner µs | Owner faults | PR µs | PR faults |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| empty | 1508 | 409 | 163 | 57 | 157 | 57 |
| one | 1522 | 415 | 174 | 62 | 166 | 66 |
| ltable | 1607 | 430 | 245 | 76 | 306 | 141 |
| lcode | 1707 | 430 | 350 | 76 | 413 | 144 |
| lvm | 1770 | 430 | 385 | 76 | 470 | 146 |
| lvm8 | 3166 | 435 | 1670 | 81 | 1743 | 151 |

The ordinary debug-build driver produced identical object files and diagnostics at both tiers on the owner branch and #3680. Median paired changes in user cycles across seven rounds of six full invocations follow.

| Input | Object files per tier | Tier 0 | Tier 1 |
| --- | ---: | ---: | ---: |
| lua | 34 | -0.182% | +0.722% |
| sqlite | 1 | -0.128% | +0.483% |
| musl | 1336 | +0.008% | +0.253% |

[Per-size observations, process measurements, phase timings, compiler image checks and the page-sharing experiment](dense-calls-and-process-startup.tar.xz)

## Factoring instruction fields and dispatching from the first two bytes

The register fields of ModRM records repeat across many opcodes. Interning those pages separately reduced the baked executable to within 68,632 bytes of the existing vector branch. The second layout puts a short-form record or a continuation descriptor in each two-byte entry. It can dispatch directly to the indexed addressing recipe. Each build passed the four full-record differential sweeps, the 113,317-case native test including the GNU oracle, the post-link baking test, and byte-for-byte listing comparisons.

The existing vector branch occupied 198,496,800 bytes. The table gives complete fresh-process user cycles relative to that branch over seven rounds of six invocations. Each round also included the version currently published in #3680.

| Layout | Baked executable bytes | Lua VM | Lua code generator | Lua tables |
| --- | ---: | ---: | ---: | ---: |
| Separate form and register pages | 198,565,432 | +10.515% | +11.820% | +13.650% |
| Two-byte continuation descriptors | 198,582,560 | +7.286% | +8.153% | +11.335% |
| Shared compact direct records | 198,599,936 | +6.888% | +7.318% | +10.803% |

The samples also record minor faults per process. The cycle profile covers 768 separate invocations of each sampled executable and stream. All measured layouts still take more cycles for these commands than the existing vector branch.

[Build patches, native correctness results, paired process counters and sampling profiles](continuation-and-register-pages.tar.xz)

## Consecutive catalogue records and direct addressing fields

The short-output experiment chose between decoding paths by output capacity and serves only as a timing control. The consecutive-record experiment consumes catalogue entries until it encounters a general form. The direct-field experiment stores complete addressing templates for unprefixed opcodes in the existing two-byte table. The latter two use the same decoding procedure across call sizes. Each layout passed the native disassembler suite, baking, differential sweeps and direct listing comparisons. The three cycle columns compare complete fresh-process commands with the existing vector branch over seven paired rounds of six runs.

| Layout | Baked executable bytes | Lua VM | Lua code generator | Lua tables |
| --- | ---: | ---: | ---: | ---: |
| Short-output experiment | 198,605,440 | +2.781% | +3.562% | +8.102% |
| Consecutive catalogue records | 198,602,680 | +8.425% | +6.420% | +11.313% |
| Direct opcode and ModRM fields | 198,589,304 | +4.251% | +2.428% | +7.851% |

The Lua VM trace classified 4,500 of 9,055 instructions as trailing-field records. The compact field representation improved fresh-process cycles over the submitted draft on all three inputs. The existing vector branch still led every comparison.

[Reproduction patches, native tests, dispatch trace and paired process counters](continuation-runs-and-inline-fields.tar.xz)

## Prefix rows and compact form dictionaries

The first layout maps prefix/opcode pairs directly to ModRM pages. The second encodes a start in 32 bits and builds shared form and operand dictionaries one row at a time. The third extracts register fields from the start record. The patches in the archive apply successively on top of the direct-field layout above.

Each candidate passed 113,317 native disassembler checks, including the GNU oracle, and the baked-table comparison. Four differential sweeps matched the submitted decoder, as did standard output and diagnostics on all three Lua binaries. The table gives median fresh-process user cycles relative to the existing vector branch across seven rounds of six runs per executable.

| Layout | Executable bytes | Lua VM | Lua code generator | Lua tables |
| --- | ---: | ---: | ---: | ---: |
| Prefix and opcode rows | 202,804,968 | +5.068% | +2.037% | +10.802% |
| Separate form and operand dictionaries | 198,591,392 | +5.455% | +4.362% | +10.012% |
| Register fields in the start record | 198,593,216 | +5.851% | +6.887% | +12.821% |

All three complete commands continued to use more cycles than the existing vector branch on each input.

[Implementation patches, native test logs, sweep digests and complete process records](prefix-rows-and-dictionaries.tar.xz)

## Sharing a common start record among sixteen neighboring keys

The decoder stores the most frequent record for a group of sixteen start keys and a bitmap of exceptions. The complete executable measured 198,613,056 bytes. The native GNU-backed suite passed 113,317 checks. All four differential sweeps and the three disassembly listings matched the submitted decoder, including diagnostics.

| Measurement | Lua VM | Lua code generator | Lua tables |
| --- | ---: | ---: | ---: |
| Fresh-process user cycles vs. the existing vector branch | +8.638% | +8.870% | +15.058% |

The medians cover seven rounds of six fresh processes for each executable and input.

[Source, baked-table and GNU tests, listing digests and process records](grouped-start-records.tar.xz)

## Uniform and interned decoder start records

The decoder resolves uniform opcode or high-nibble groups directly and shares identical sequences for the remaining groups. The complete executable measured 198,597,544 bytes, compared with 198,496,800 bytes for the existing vector executable and 204,858,744 bytes for the submitted escape decoder. The native GNU-backed suite passed 113,317 checks. All four differential sweeps and the three disassembly listings matched the submitted decoder, including diagnostics.

| Measurement | Lua VM | Lua code generator | Lua tables |
| --- | ---: | ---: | ---: |
| Fresh-process user cycles vs. the existing vector branch | +9.137% | +7.988% | +15.140% |

The medians cover seven rounds of six fresh processes for each executable and input.

[Source, baked-table and GNU tests, listing digests and process records](radix-start-records.tar.xz)

## Writing the address and instruction bytes in one masked store

The formatter expands the address and instruction bytes to hexadecimal digits together, then places them in the 56-byte listing prefix. The native fixture passed 108,864 checks of truncated capacity, offsets and addresses. The GNU disassembler agreed on all 13,319 catalogue entries and 10,001 generated instructions. Listings, assembly and diagnostics for all three Lua binaries matched the current vector executable.

Each cell gives median warmed decode-and-list cycles per instruction followed by the change in fresh-process user cycles relative to the current vector executable. Warmed values cover three native measurements. Process values use seven paired rounds with six invocations of each executable per round. Both run under the 9700X lock.

| Decoder and formatter | Lua VM | Lua code generator | Lua tables |
| --- | ---: | ---: | ---: |
| Current vector | 100.43 / +0.00% | 98.13 / +0.00% | 95.15 / +0.00% |
| Submitted operand templates | 97.91 / +14.66% | 96.04 / +13.13% | 87.98 / +24.97% |
| Submitted with new prefix | 98.27 / +12.22% | 96.28 / +10.79% | 89.37 / +22.62% |
| Compact operand fields | 94.32 / +6.10% | 88.94 / +4.33% | 84.42 / +12.55% |
| Compact with new prefix | 93.54 / +5.60% | 87.66 / +3.84% | 83.25 / +11.64% |

The compact fields with the new prefix still cost more in whole processes on all three inputs.

[Formatter patch, guarded fixture, complete test results and counters](single-store-listing-prefix.tar.xz)

## Adjacent-byte keys in the instruction-start table

The flat key uses the next two bytes in little-endian order. The window variant gathers eight overlapping start descriptors and selects at actual instruction boundaries. All three decoders reproduced the frozen integer, vector, and address sweep digests and passed 113,317 native checks including both GNU objdump comparisons. The locked Ryzen 9700X ran 11 input lengths for each of five streams, in three rounds with the same inputs on all four builds. The flat key beat the historical decoder in every cell but lost to the compact layout in all 55.

| Decoder | Baseline | Sizes at parity or faster | Median cycles ratio | Maximum ratio |
| --- | --- | ---: | ---: | ---: |
| compact | legacy | 55/55 | 0.5932 | 0.8908 |
| pairkey | legacy | 55/55 | 0.6347 | 0.9606 |
| pairkey | compact | 0/55 | 1.0579 | 1.1120 |
| pairwindow | legacy | 37/55 | 0.9144 | 1.1615 |
| pairwindow | compact | 0/55 | 1.4920 | 2.1394 |

[Source, GNU checks, frozen checksums and every timing sample](decode-adjacent-byte-keys.tar.xz)

## Streaming complete listings across decode packets

The listing command keeps its text buffer across decoder calls and flushes completed lines on the final status, including a truncated instruction. A 256-record decode buffer with the compact operand tables and a single-store listing prefix beat the historical scalar decoder on all 430 cells for both nanoseconds and core cycles per instruction. Each cell is the median ratio across three interleaved processes per side.

| Stream | Sizes faster | Slowest time ratio | Slowest cycle ratio |
| --- | ---: | ---: | ---: |
| compiler | 86/86 | 0.9223 | 0.9227 |
| vector | 86/86 | 0.5463 | 0.5465 |
| lvm | 86/86 | 0.7567 | 0.7568 |
| lcode | 86/86 | 0.7470 | 0.7469 |
| ltable | 86/86 | 0.6520 | 0.6511 |

Seven paired rounds of six fresh disassembler processes also compared the ordinary 1,024-record compact listing with 64- and 256-record streaming, against the previous vector executable. The table shows changes in user cycles.

| Lua section | Compact, 1,024 | Streaming, 64 | Streaming, 256 |
| --- | ---: | ---: | ---: |
| lvm | +4.690% | +0.045% | -1.575% |
| lcode | +3.774% | -4.045% | -2.720% |
| ltable | +11.978% | -2.311% | -0.675% |

Both variants matched the reference assembly, listing, diagnostics and exit status on 24 synthetic boundary files and all three real Lua text sections. The permanent regression checks both output modes when a VEX prefix immediately follows 256 complete instructions. GNU objdump and reassembly agreed on all 13,319 catalogue cases and 10,001 generated cases, and the decoder passed 113,317 checks including 516 guarded inputs.

[Every per-size sample, process measurements, output digests, source and regression](streaming-listing-output.tar.xz)

## Streaming complete listings in normal compilation

Compiler revision `5d8ee885e`. Ordinary compilation does not request a listing. This checks the whole-process cost of linking the new streaming and formatting code. All 2,742 debug objects, diagnostics and standard output matched the reference over both configurations. Each entry gives the change in user cycles on the locked Ryzen 9700X. Each of five paired rounds compared the median of three fresh compiler processes.

| Configuration | Lua | SQLite | musl |
| --- | ---: | ---: | ---: |
| tier0 | -0.551% | +0.030% | -0.379% |
| tier1 | +0.508% | +0.467% | -0.031% |

[Counter samples, output comparisons, tests and measurement scripts](whole-compiler-stream256.tar.xz)

## Whole-compiler controls for the streaming disassembler

The earlier five-round comparison found increased Tier 1 user cycles on Lua and SQLite for the submitted streaming decoder at `5d8ee885e`. In eight further locked rounds, four labels rotated the two executables through different launch orders. Each label contributed the median of four complete compiler processes. The paired ratio uses the sum of the two candidate medians divided by the sum of the two original medians. The two same-executable columns quantify repeatability.

| Input | Earlier comparison | Four-label comparison | Rounds meeting baseline | Original label 2 vs. 1 | Candidate label 2 vs. 1 |
| --- | ---: | ---: | ---: | ---: | ---: |
| lua | +0.508% | +0.767% | 0/8 | +0.013% | -0.061% |
| sqlite | +0.467% | +0.573% | 0/8 | +0.004% | +0.007% |

[Counter samples, output comparisons, tests and measurement scripts](streaming-whole-controls.tar.xz)

## Sharing the decoder across compiler translation units

The standalone benchmark keeps its own baked tables. In the complete compiler the first candidate shares the driver’s decoder across translation units, and the second also shares the assembly and listing formatters. The comparison held the 256-record listing buffer constant. Seven paired rounds ran six fresh disassembly processes per build on each Lua input. Each cell gives the median percentage change in user cycles against the same original compiler in that round. The submitted streaming implementation was repeated as a control.

| Input | Submitted streaming | Share decoder | Share decoder and formatters |
| --- | ---: | ---: | ---: |
| lvm | +5.253% | -0.047% | +2.552% |
| lcode | +2.390% | -2.616% | -1.637% |
| ltable | +11.411% | -5.268% | -2.387% |

In both output modes, all 24 boundary files and three Lua binaries retained standard output, diagnostics and exit status. Both shared implementations passed 113,317 decoder checks, including 516 guard-page cases. GNU objdump and reassembly agreed on all 13,319 catalogue and 10,001 generated instructions. This table measures disassembly processes. The dense decode sweep and normal compiler processes have separate samples.

[Counter samples, output comparisons, tests and measurement scripts](shared-decoder-processes.tar.xz)

## Shared decoder at every instruction count and in ordinary compilation

The shared decoder and the version that also shares formatted output were timed against the historical scalar decoder on five streams in three interleaved rounds. Each stream includes lengths one through 64 and 22 larger counts through 1,024. The table counts the lengths at or below the scalar time and core cycles per instruction. Each length uses its median paired ratio.

| Build | Stream | Time passing | Cycles passing | Median cycle ratio | Largest |
| --- | --- | ---: | ---: | ---: | ---: |
| shareddecode | compiler | 86/86 | 86/86 | 0.86117 | 0.93362 |
| shareddecode | vector | 86/86 | 86/86 | 0.39136 | 0.54783 |
| shareddecode | lvm | 86/86 | 86/86 | 0.68528 | 0.74474 |
| shareddecode | lcode | 86/86 | 86/86 | 0.72369 | 0.75220 |
| shareddecode | ltable | 86/86 | 86/86 | 0.63412 | 0.65309 |
| sharedlisting | compiler | 86/86 | 86/86 | 0.86806 | 0.94552 |
| sharedlisting | vector | 86/86 | 86/86 | 0.39475 | 0.55214 |
| sharedlisting | lvm | 86/86 | 86/86 | 0.68747 | 0.74944 |
| sharedlisting | lcode | 86/86 | 86/86 | 0.72822 | 0.75570 |
| sharedlisting | ltable | 86/86 | 86/86 | 0.63612 | 0.65229 |

Normal compilation reproduced all 2,742 debug objects and both compiler streams for each build. Five paired rounds ran three fresh processes per build. The table gives median changes in user cycles against the original compiler.

| Build | Tier | Lua | SQLite | musl |
| --- | --- | ---: | ---: | ---: |
| shareddecode | tier0 | -0.021% | +0.397% | -0.035% |
| shareddecode | tier1 | +0.323% | +0.084% | +0.022% |
| sharedlisting | tier0 | +0.103% | -0.117% | +0.008% |
| sharedlisting | tier1 | +0.638% | +0.258% | +0.141% |

[Counter samples, output comparisons, tests and measurement scripts](shared-decoder-sweeps.tar.xz)

## Complete Lua listings across four executable placements

The exact submitted image at `bab880d1a` and its stacked parent `51bdf42ff` were rebuilt at four code placements (0, 256, 1,024 and 3,072 bytes). Each of three rounds rotated the labels for parent, PR and an unchanged parent control. Each label ran 24 processes per round, three processes for each of two fresh executable copies at each placement. Values are changes in median process user cycles against the parent in the same round. Each of the three real listings took more cycles on the PR in every round.

| Input | Round 1 | Round 2 | Round 3 | Median change | Parent control median |
| --- | ---: | ---: | ---: | ---: | ---: |
| Lua VM | +6.24% | +7.70% | +20.55% | +7.70% | +0.35% |
| Lua code generator | +6.50% | +7.93% | +6.87% | +6.87% | -0.36% |
| Lua tables | +42.93% | +10.95% | +12.82% | +12.82% | +3.45% |

[Counter samples, output comparisons, tests and measurement scripts](exact-parent-listing-placements.tar.xz)

## Branch misses on short and repeated Lua listings

Seven rotated rounds ran two fresh copies of each binary at the same code placement, using the submitted decoder, its exact stacked parent and a second copy of that parent as a control. The short Lua listings use fewer retired instructions and incur more branch misses and minor faults. Repeating the VM stream 96 times in the same process lowers total cycles despite additional misses. Median major page faults were zero for all builds on all four inputs. These medians identify the short-listing cost. They do not isolate the cost of an individual branch.

| Listing | User cycles | Retired instructions | Branches | Branch misses | Minor faults, parent / PR |
| --- | ---: | ---: | ---: | ---: | ---: |
| empty | -0.75% | +0.96% | +1.17% | +2.26% | 76 / 75 |
| ltable | +11.49% | -8.47% | +6.58% | +51.57% | 109 / 117 |
| lvm | +7.90% | -5.76% | +7.06% | +53.72% | 105 / 117 |
| repeated | -6.72% | -5.81% | +7.10% | +20.89% | 156 / 168 |

[Counter samples, output comparisons, tests and measurement scripts](fresh-and-repeated-counters.tar.xz)

## Real decoder routes and complete compilation across four placements

The exact stacked parent, submitted decoder and unchanged control ran 24 fresh compiler processes per build and round (four code placements, two copies and three runs). The table gives the user-cycle changes against the parent in each of three rounds.

| Compilation | PR | Unchanged control |
| --- | --- | --- |
| lua | +0.099%, +0.141%, +0.103% | +0.086%, +0.134%, +0.055% |
| sqlite | +0.003%, -0.016%, +0.141% | +0.057%, -0.133%, -0.096% |

A separate route census decoded three complete raw streams in 256-instruction batches. The last column counts instructions that used either a direct placed-field recipe or the trailing operand recipe.

| Lua file | Instructions | Bytes | Direct or trailing recipe |
| --- | ---: | ---: | ---: |
| lvm | 9,055 | 35,311 | 4,499 |
| lcode | 7,433 | 26,600 | 4,850 |
| ltable | 2,507 | 8,256 | 1,229 |

Two follow-up implementations share the final row write and move the recipe unpacker out of line, respectively. Both reproduced every decoded field, count, consumed length and status for 210,501 protected slices, covering three input extents at every byte offset.

[Counter samples, output comparisons, tests and measurement scripts](real-routes-and-compilations.tar.xz)

## Sampled branch misses along the complete listing path

The native profiles sampled one user-mode branch miss per 337 events. Each fresh profile started 64 CLI processes on the ordinary Lua text. Each repeated profile started two processes on a stream concatenated 96 times. All eight recordings reported zero lost samples. The decoder itself accumulated more samples at the submitted revision in all four comparisons. The operand formatter also accounted for a substantial share. The symbol-level samples complement the independent seven-round counter totals.

The cells give parent / submitted sample counts.

| Listing | Decoder | Operand formatter | Listing driver | Total |
| --- | ---: | ---: | ---: | ---: |
| lvm fresh | 54 / 112 | 407 / 435 | 252 / 245 | 1,003 / 1,097 |
| lvm repeated | 203 / 310 | 867 / 1,051 | 593 / 628 | 1,906 / 2,297 |
| ltable fresh | 6 / 29 | 99 / 113 | 66 / 62 | 387 / 421 |
| ltable repeated | 27 / 77 | 200 / 235 | 135 / 133 | 466 / 550 |

[Counter samples, output comparisons, tests and measurement scripts](profiled-listing-branch-sites.tar.xz)

## Shared decoded-record writes on short and repeated listings

Both candidates matched the parent’s listings and assembly output for the three Lua streams. Both passed the 10,001-instruction GNU objdump oracle, 113,317 decoder checks and 516 guarded cases. The native measurements rotated two executable copies and took five process samples per copy in each of three rounds. Sharing the final row write improved short inputs relative to the submitted decoder, but each short listing still used more cycles than the exact stacked parent. All three candidates improved on that parent for the repeated streams.

| Listing | Submitted | Shared write | Out-of-line write | Parent control |
| --- | ---: | ---: | ---: | ---: |
| VM | +8.66% | +7.29% | +9.11% | +3.48% |
| Code generator | +6.24% | +3.35% | +3.26% | +0.94% |
| Tables | +11.90% | +8.14% | +10.35% | +2.01% |
| VM ×96 | -6.88% | -8.07% | -7.83% | -0.22% |
| Code generator ×96 | -10.24% | -11.78% | -12.25% | -0.41% |
| Tables ×96 | -10.52% | -12.23% | -12.23% | -0.14% |

[Counter samples, output comparisons, tests and measurement scripts](complete-shared-record-writes.tar.xz)

## Mnemonic writes and register operands in complete disassembler processes

The first comparison bounds the mnemonic and decimal copies with byte masks. The second experiment packs the register operand spellings. Every candidate passed the 10,001-instruction GNU objdump comparison, 113,317 decoder checks and 516 guarded cases. The native runs rotated two executable copies and measured five fresh CLI processes per copy in each of three rounds. Each cell is the median paired cycle change against the exact stacked parent. Masked writes lowered cycles on the short Lua VM and code-generator listings by 3.42% and 4.51%, respectively. The short Lua table listing still cost 3.10% more. All six repeated-stream comparisons of those two formatter variants beat the parent.

| Listing | Submitted | Masked writes | Precomputed prefixes | Parent control |
| --- | ---: | ---: | ---: | ---: |
| Lua VM | +5.26% | -3.42% | -0.17% | +1.67% |
| Lua code generator | +3.51% | -4.51% | -3.49% | +0.71% |
| Lua tables | +9.47% | +3.10% | +3.61% | +0.27% |
| Lua VM ×96 | -7.92% | -14.69% | -11.01% | -0.07% |
| Lua code generator ×96 | -10.93% | -18.05% | -14.45% | +0.15% |
| Lua tables ×96 | -11.59% | -17.75% | -12.74% | -0.11% |

| Listing | Submitted | Gathered registers | Packed registers | Parent control |
| --- | ---: | ---: | ---: | ---: |
| Lua VM | +2.53% | +2.42% | +0.73% | +2.53% |
| Lua code generator | +5.21% | +3.16% | +1.64% | +0.20% |
| Lua tables | +9.58% | +9.31% | +6.07% | +1.02% |
| Lua VM ×96 | -7.09% | -7.60% | -8.82% | +0.46% |
| Lua code generator ×96 | -11.11% | -11.25% | -11.64% | -0.45% |
| Lua tables ×96 | -10.76% | -10.75% | -12.34% | +1.51% |

[Counter samples, output comparisons, tests and measurement scripts](complete-formatting-strategies.tar.xz)

## Address and byte prefixes across real instruction counts

The two prefix writers preserved the address, spaces and hexadecimal bytes of 18,995 Lua instructions. Each also passed 108,864 comparisons at protected capacities and source offsets. The native runs measured 268 real instruction-count windows across the three streams. Neither writer beat the submitted prefix at every count. The timings here cover just the 56-byte prefix.

| Writer | At parity | Median ticks / submitted | Largest ratio |
| --- | ---: | ---: | ---: |
| Place nibble positions | 260/268 | 0.99886 | 1.00456 |
| Shift the source bytes | 239/268 | 1.00000 | 1.10057 |

[Counter samples, output comparisons, tests and measurement scripts](nibble-order-listing-prefixes.tar.xz)

## Complete listing processes with decimal digit pairs

Each candidate reproduced both listing and assembly streams and passed GNU objdump on 13,319 catalogue forms and 10,001 generated instructions. Three rotated rounds measured five fresh processes on each of two executable copies. The baseline is the exact stacked parent of #3680. The combined formatter lowered cycles across all three repeated listings, and on the short VM and code generator. The short Lua table listing still took 3.86% more cycles.

**Four decimal pairs**

| Listing | Submitted revision | Candidate | Parent control |
| --- | ---: | ---: | ---: |
| Lua VM | +2.512% | -2.399% | +1.952% |
| Lua code generator | +7.374% | -0.960% | +0.078% |
| Lua tables | +11.331% | +5.678% | +1.179% |
| Lua VM ×96 | -7.114% | -13.028% | +0.307% |
| Lua code generator ×96 | -10.757% | -17.905% | -0.156% |
| Lua tables ×96 | -11.620% | -18.061% | -0.326% |

**Masked mnemonic plus four decimal pairs**

| Listing | Submitted revision | Candidate | Parent control |
| --- | ---: | ---: | ---: |
| Lua VM | +5.899% | -3.596% | +3.032% |
| Lua code generator | +4.960% | -4.188% | -0.870% |
| Lua tables | +10.859% | +3.863% | +1.926% |
| Lua VM ×96 | -7.076% | -16.200% | +0.392% |
| Lua code generator ×96 | -11.025% | -21.083% | +0.117% |
| Lua tables ×96 | -11.498% | -20.195% | +0.349% |

[Counter samples, output comparisons, tests and measurement scripts](pair-decimals-complete-processes.tar.xz)

## Formatting real instruction windows with decimal digit pairs

At 268 actual instruction counts and three starting-position seeds from the Lua VM, code generator and table objects, the masked-mnemonic and decimal-pair implementation reduced formatting cycles in all 268 comparisons against the submitted formatter. The harness decodes each source before timing and verifies the output length. The separate short fresh-process table listing still took 3.86% more cycles than the PR parent.

| Formatter | At parity | Median ratio | Largest ratio |
| --- | ---: | ---: | ---: |
| digitlanes | 3/268 | 1.03400 | 1.09031 |
| pairlanes | 265/268 | 0.94101 | 1.03748 |
| maskedpairs | 268/268 | 0.89187 | 0.98794 |
| packeddecimal | 264/268 | 0.92693 | 1.03682 |

[Counter samples, output comparisons, tests and measurement scripts](listing-windows-decimal-mnemonics.tar.xz)

## Combined decoder across every measured scalar call size

The combined masked-mnemonic and decimal-pair compiler beat the original scalar decoder in all 430 paired stream-size comparisons, on both nanoseconds and cycles per instruction. Each cell is the median of three paired Release runs on the 9700X. The compiler and vector instruction pools and three dense Lua streams each supplied 86 call sizes, from one to 1,024 instructions per call. These counters time decoding after initialization. In the separate benchmark that starts a fresh process and prints one listing, the Lua table listing still takes 3.86% more cycles than the exact PR parent.

| Stream | Sizes at parity or faster | Median time ratio | Largest time ratio | Median cycle ratio | Largest cycle ratio |
| --- | ---: | ---: | ---: | ---: | ---: |
| compiler | 86/86 | 0.8646 | 0.9424 | 0.8645 | 0.9422 |
| vector | 86/86 | 0.3931 | 0.5490 | 0.3932 | 0.5493 |
| lvm | 86/86 | 0.6859 | 0.7635 | 0.6864 | 0.7637 |
| lcode | 86/86 | 0.7257 | 0.7489 | 0.7261 | 0.7490 |
| ltable | 86/86 | 0.6327 | 0.6497 | 0.6329 | 0.6498 |

[Counter samples, output comparisons, tests and measurement scripts](combined-formatter-scalar-decode-widths.tar.xz)

## Partial-buffer checks for plain mnemonics and relative branches

A direct writer for plain mnemonics and relative branches uses the mnemonic length from the existing catalogue plan and commits only complete output fragments. An operand-free mnemonic can copy its terminating byte together with its spelling. Dots and signs in a relative expression are separate one-byte fragments. A decimal magnitude is one fragment.

The three seeds decoded 14,169, 14,170 and 14,169 catalogue examples across two address modes, including 852, 853 and 852 instructions with explicitly inserted and decoded address-size prefixes. All examples had formatting plans. A protected destination checked 10,100,407 capacities across the three seeds, including four bytes preceding the output, the complete offered space, null outputs and capacity zero. Return values and visible bytes matched both the current and composed formatters’ respective references.

These exploratory cycle ratios are from the cloud machine. The table gives sizes at or below the comparator and the largest median ratio in parentheses. Each cell uses three seeds. The composed build includes the previously measured masked spelling and decimal writes. Validation on the exclusive 9700X and complete process comparisons are separate.

| Format | Capacities | Current-tree candidate vs scalar | Candidate vs current-tree formatter | Composed vs scalar | Composed vs previous formatter |
| --- | ---: | ---: | ---: | ---: | ---: |
| Mnemonic | 106 | 106/106 (0.556) | 106/106 (0.834) | 106/106 (0.601) | 84/106 (1.122) |
| Relative target | 170 | 170/170 (0.691) | 170/170 (0.858) | 164/170 (1.334) | 166/170 (1.294) |
| Address-size mnemonic | 106 | 106/106 (0.577) | 106/106 (0.857) | 106/106 (0.613) | 97/106 (1.027) |
| Address-size relative target | 170 | 170/170 (0.711) | 170/170 (0.832) | 164/170 (1.433) | 165/170 (1.376) |
| Displacement-size relative target | 172 | 172/172 (0.638) | 172/172 (0.844) | 161/172 (2.215) | 162/172 (2.126) |
| Both prefixes and relative target | 172 | 172/172 (0.666) | 172/172 (0.829) | 161/172 (2.192) | 161/172 (2.074) |

[Counter samples, output comparisons, tests and measurement scripts](bounded-mnemonic-branch-writes.tar.xz)

## Relative decimal formatting at protected and ordinary destinations

The formatter constructs the ten decimal positions for a 32-bit relative magnitude in SIMD registers, stores them into local memory, then copies exactly the significant digits that fit. The destination can end at a protected page or at any of five tested ordinary alignments. All 5,376 capacity and placement combinations beat the historical scalar formatter. Of 4,104 relative-branch combinations, 4,103 beat the previous masked-spelling and decimal formatter and one tied. Operand-free mnemonics still lost to the previous formatter at some larger capacities.

Each of three seeds used the real template decoder and explicitly initialized the encoder tables used by the generator, as the repository’s disassembler test does. The generated examples covered 10,100,407 protected capacities in total, including explicit address-size overrides in both ordinary and displacement-prefixed instructions. The returned lengths and the entire output buffers matched. The scalar and previous-formatter timings are independent function calls and include the work of writing the result. Each cell is a median of three interleaved seeds on the exclusive Ryzen 7 9700X. The relative-column medians use candidate cycles divided by the previous formatter’s cycles.

| Destination | At or below scalar | Worst scalar ratio | Relative sizes at or below previous | Median relative ratio | Operand-free sizes at or below previous |
| --- | ---: | ---: | ---: | ---: | ---: |
| Protected page end | 896/896 | 0.574 | 684/684 | 0.489 | 169/212 |
| Aligned | 896/896 | 0.565 | 684/684 | 0.488 | 169/212 |
| Offset 1 | 896/896 | 0.570 | 684/684 | 0.489 | 169/212 |
| Offset 15 | 896/896 | 0.569 | 684/684 | 0.491 | 168/212 |
| Offset 31 | 896/896 | 0.573 | 684/684 | 0.490 | 169/212 |
| Offset 63 | 896/896 | 0.570 | 684/684 | 0.486 | 168/212 |

[Counter samples, output comparisons, tests and measurement scripts](bounded-relative-decimal-copies.tar.xz)

## Native qualification of the relative-only decimal writer

This revision of the template decoder selects the new decimal writer only for relative branch targets. It handles the bare, address-size, displacement-size and combined prefix forms. All 4,104 input-capacity and destination-placement comparisons beat both the historical scalar implementation and the previous optimized formatter. The complete Release compiler passed its GNU disassembly and reassembly tests and matched the assembly and annotated listings for all three Lua input streams.

| Destination offset | Relative comparisons | Median vs scalar | Worst vs scalar | Median vs previous | Worst vs previous |
| --- | ---: | ---: | ---: | ---: | ---: |
| edge | 684/684 | 0.4603 | 0.5106 | 0.4703 | 0.9510 |
| 0 | 684/684 | 0.4615 | 0.5160 | 0.4702 | 0.9508 |
| 1 | 684/684 | 0.4569 | 0.5129 | 0.4704 | 0.9508 |
| 15 | 684/684 | 0.4607 | 0.5175 | 0.4715 | 0.9603 |
| 31 | 684/684 | 0.4580 | 0.5122 | 0.4731 | 0.9509 |
| 63 | 684/684 | 0.4595 | 0.5098 | 0.4715 | 0.9522 |

[Counter samples, output comparisons, tests and measurement scripts](relative-only-native-qualification.tar.xz)

## Whole listing processes with the relative-target writer

The relative-target writer passed all 4,104 per-capacity comparisons on the 9700X and preserved the 48 assembly and listing streams. The table compares the complete compiler processes against the PR parent in five paired rounds of five runs per alias with two interleaved executable copies. Negative values use less wall time or fewer user cycles. The short Lua table listing still used 3.602% more user cycles than the PR parent.

| Listing | Relative writer wall | Relative writer cycles | Previous optimized wall | Previous optimized cycles | Submitted wall | Submitted cycles |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| lvm (short) | +1.000% | -5.002% | -0.539% | -6.237% | +4.453% | +1.321% |
| lcode (short) | +0.217% | -3.550% | -3.035% | -9.608% | +3.947% | +2.281% |
| ltable (short) | +6.136% | +3.602% | +3.390% | +0.723% | +6.568% | +7.945% |
| lvm (repeated) | -14.272% | -14.401% | -16.100% | -16.057% | -7.186% | -7.096% |
| lcode (repeated) | -18.535% | -18.758% | -20.796% | -21.035% | -11.035% | -10.887% |
| ltable (repeated) | -18.456% | -18.979% | -20.140% | -20.794% | -10.856% | -11.044% |

[Counter samples, output comparisons, tests and measurement scripts](relative-target-processes.tar.xz)

## Inline mnemonic plans across real listing windows and full commands

The listing plan stores short mnemonics inline. Across three seeds the candidate matched the preceding formatter on 10,100,407 guarded capacities. The complete GNU round-trip tests passed for 13,319 catalogue instructions and 10,001 generated instructions. All twelve listing and assembly output streams from each compiler matched. At all 268 real listing widths the revised implementation used fewer cycles than the submitted PR. The median ratio was 0.9240.

Each complete command ran five times per alias in each of five rounds. The driver interleaved two executable copies. The short Lua table command used more cycles than the parent in spite of the improved already-decoded listing windows.

| Input | Inline wall | Inline cycles | Earlier formatter wall | Earlier formatter cycles | Relative writer wall | Relative writer cycles |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Lua VM short | +0.475% | -4.292% | +0.404% | -5.820% | +0.797% | -4.510% |
| Lua code generator short | +0.293% | -4.285% | -2.131% | -8.703% | +0.514% | -4.044% |
| Lua table short | +5.702% | +3.872% | +3.947% | +1.650% | +4.823% | +2.265% |
| Lua VM repeated | -15.033% | -15.059% | -16.173% | -16.215% | -14.458% | -14.500% |
| Lua code generator repeated | -18.787% | -19.017% | -20.576% | -20.729% | -18.601% | -18.806% |
| Lua table repeated | -18.898% | -19.371% | -19.251% | -20.389% | -18.228% | -18.972% |

[Counter samples, output comparisons, tests and measurement scripts](inline-mnemonic-complete-listings.tar.xz)

## Standalone and stacked relative-target formatters

A standalone relative formatter was built both on main and with the catalogue decoder and prior formatter changes. All six builds agreed on the 72 captured stream digests for assembly and listing mode. The non-stacked compiler used fewer cycles on each repeated input. The table gives median paired changes across five rounds. The comparison for the stacked compiler uses its own PR parent.

| Input | Main-based wall | Main-based cycles | Stacked wall | Stacked cycles |
| --- | ---: | ---: | ---: | ---: |
| Lua VM short | -0.325% | -0.128% | -0.271% | -6.065% |
| Lua code generator short | -0.091% | +0.150% | -0.448% | -5.676% |
| Lua table short | +0.610% | +0.004% | +3.905% | +1.884% |
| Lua VM repeated | -1.547% | -1.450% | -15.674% | -15.671% |
| Lua code generator repeated | -1.286% | -1.493% | -20.514% | -20.700% |
| Lua table repeated | -1.738% | -1.895% | -20.928% | -21.629% |

[Counter samples, output comparisons, tests and measurement scripts](relative-formatter-separate-builds.tar.xz)

## Opcode placement across the pages used by real decoder lookups

The decoder trace records a table lookup at the first decoded instruction byte after applicable prefixes. Layout search considered every selection of nine index bits per 4 KiB page and three nested index bits per 64-byte line. Rotating the first opcode byte right by three reduced the page count in all three inputs and kept the observed cache-line count. The builder and decoder use the same permutation. All 65,536 canonical entries matched the original table byte for byte. Three real code streams produced identical decoded records through every measured truncation.

| Input | Start-table lookups | Original pages | Rotated pages | Cache lines in both layouts |
| --- | ---: | ---: | ---: | ---: |
| Lua code generator | 7,141 | 47 | 42 | 345 |
| Lua table | 2,413 | 48 | 45 | 271 |
| Lua VM | 7,276 | 42 | 41 | 277 |

[Counter samples, output comparisons, tests and measurement scripts](start-table-opcode-order.tar.xz)

## Two-operand register and memory forms in complete listings

For two-operand ModRM instructions the listing plan records which operand comes first. Undecorated plans then use the existing register and memory writers directly. The formatter agreed with the previous revision on all 10,100,407 protected capacities. Both complete compilers passed the GNU oracle on 13,319 catalogue and 10,001 generated instructions, 113,317 decoder cases and 516 guarded cases. The listing and assembly streams matched for each input.

| Real listing window comparison | Faster widths | Median cycle ratio | Largest ratio |
| --- | ---: | ---: | ---: |
| Submitted PR | 268/268 | 0.8244 | 0.8881 |
| Inline mnemonic | 268/268 | 0.8835 | 0.9803 |

Complete commands ran under the 9700X lock in five rotated rounds with two separately placed labels, two executable copies per label and five runs per copy. Both new builds reduced cycles on the three repeated inputs. The short Lua table listing exceeded the parent in elapsed time and cycles.

| Listing | Pair wall | Pair cycles | Pair and rotated table wall | Pair and rotated table cycles | Previous inline wall | Previous inline cycles |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Lua VM short | -2.318% | -9.152% | +0.545% | -5.219% | +2.335% | -1.707% |
| Lua generator short | -3.474% | -9.972% | -3.917% | -10.842% | +0.509% | -2.900% |
| Lua table short | +3.961% | +1.482% | +3.132% | +0.493% | +5.428% | +6.153% |
| Lua VM repeated | -23.260% | -23.554% | -21.659% | -21.788% | -14.857% | -14.971% |
| Lua generator repeated | -27.103% | -27.352% | -24.927% | -25.306% | -18.506% | -18.705% |
| Lua table repeated | -26.771% | -27.814% | -24.718% | -25.587% | -18.364% | -19.006% |

[Counter samples, output comparisons, tests and measurement scripts](paired-modrm-complete-listings.tar.xz)

## Decoding real instructions with four-byte start records

The original 65,536-entry decode-start table occupies 512 KiB. A four-byte layout reconstructs the register fields and descriptor flags after each lookup. The bake step checks every expanded entry against the canonical eight-byte record. Real code streams were also checked at every measured truncation.

| 256 KiB table ordering | Real code window | Widths at parity with canonical table | Median cycle ratio | Maximum ratio |
| --- | --- | ---: | ---: | ---: |
| Opcode order | Decoded records | 0/268 | 1.2257 | 1.3567 |
| Opcode order | Decoded records and listing | 0/268 | 1.0950 | 1.1412 |
| Rotated opcode order | Decoded records | 0/268 | 1.3280 | 1.4858 |
| Rotated opcode order | Decoded records and listing | 0/268 | 1.1357 | 1.1932 |


[Counter samples, output comparisons, tests and measurement scripts](packed-decode-start-records.tar.xz)

## ModRM roles and command buffer sizes on short and repeated listings

The formatter decodes the named ModRM operand roles directly and emits their registers, memory operands and immediates in plan order. Its 13,319 catalogue and 10,001 generated instructions matched GNU objdump, and the native decoder checked 113,317 cases and 516 guarded cases. The real listing sweep covered 268 truncation lengths. The complete-command comparison uses five rotated rounds, two process copies and five runs per copy on the 9700X. Changes are relative to the mean of two parent labels in each round.

| Listing | Operand formatter wall | Cycles | With rotated opcode table wall | Cycles |
| --- | ---: | ---: | ---: | ---: |
| Lua VM short | -2.069% | -9.314% | +0.334% | -5.475% |
| Lua code generator short | -3.244% | -8.984% | -2.956% | -8.140% |
| Lua table short | +3.575% | +4.229% | +3.579% | -0.231% |
| Lua VM repeated | -24.871% | -25.186% | -22.980% | -23.289% |
| Lua code generator repeated | -28.597% | -29.031% | -26.443% | -26.837% |
| Lua table repeated | -28.669% | -29.823% | -26.343% | -27.449% |

Changing the CLI text buffer on the preceding register-pair implementation also left the short Lua table command over parity. All four variants reproduced the GNU checks and complete listing and assembly streams.

| Buffer | Short Lua table wall | Short Lua table cycles | Repeated Lua table wall | Repeated Lua table cycles |
| --- | ---: | ---: | ---: | ---: |
| 8 KiB | +5.717% | +3.361% | -18.523% | -22.463% |
| 16 KiB | +3.966% | +1.344% | -21.356% | -23.764% |
| 32 KiB | +3.991% | +1.473% | -23.250% | -24.651% |
| 64 KiB | +4.442% | +1.407% | -24.050% | -24.995% |


[Counter samples, output comparisons, tests and measurement scripts](modrm-roles-and-command-buffers.tar.xz)

## Bounded register operands at protected page ends

The encoder can omit an address-size prefix on a register-only instruction. This harness inserts the actual prefix and decodes it again before measuring. All eight operand-order, address-size and encoding classes contain records. Each bounded spelling was compared with the independent reference, including the bytes before and after the destination and null-output calls.

Both writers shift or copy bytes that would otherwise issue a masked store across a protected page. The aligned writer expands the live bytes into the final mapped cache line. The copy writer first packs the spelling in a local array. Each listed placement has 1,814 class/capacity combinations. The table uses the median of three paired seeds on the 9700X.

| Output placement | Writer | At or below scalar | Median cycles / scalar | Maximum |
| --- | --- | ---: | ---: | ---: |
| Immediately before protected page | aligned | 1814/1814 | 0.2876 | 0.7316 |
| Immediately before protected page | copied | 1814/1814 | 0.3190 | 0.7985 |
| Page-aligned ordinary output | aligned | 1814/1814 | 0.2935 | 0.6951 |
| Page-aligned ordinary output | copied | 1814/1814 | 0.3170 | 0.8004 |
| Ordinary output at offset one | aligned | 1814/1814 | 0.3019 | 0.7036 |
| Ordinary output at offset one | copied | 1814/1814 | 0.3139 | 0.8044 |


[Counter samples, output comparisons, tests and measurement scripts](register-stores-at-page-ends.tar.xz)

## Register spellings at six destination placements

Both register-pair writers were measured at six destination placements across eight real encoding classes, including explicitly decoded address-size prefixes. For each seed, repeated samples at the same class and capacity were combined before the three paired seed ratios. Each comparison includes every capacity zero through the complete spelling and the additional large output capacities in the harness.

| Output position | Aligned writer at parity with scalar | Median ratio | Maximum | Local copy at parity with scalar | Median ratio | Maximum |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Immediately before protected page | 1814/1814 | 0.2876 | 0.7316 | 1814/1814 | 0.3190 | 0.7985 |
| Ordinary buffer +0 | 1814/1814 | 0.2935 | 0.6951 | 1814/1814 | 0.3170 | 0.8004 |
| Ordinary buffer +1 | 1814/1814 | 0.3019 | 0.7036 | 1814/1814 | 0.3139 | 0.8044 |
| Ordinary buffer +15 | 1814/1814 | 0.2878 | 0.7012 | 1814/1814 | 0.3098 | 0.7845 |
| Ordinary buffer +31 | 1814/1814 | 0.2959 | 0.6931 | 1814/1814 | 0.3145 | 0.8004 |
| Ordinary buffer +63 | 1814/1814 | 0.2914 | 0.6981 | 1814/1814 | 0.3291 | 0.7979 |


[Counter samples, output comparisons, tests and measurement scripts](six-register-output-placements.tar.xz)

## Listing failure offsets and truncation precedence

The streamed decoder at `bab880d1a` reported output failures at the end of a different decode packet than its parent. For 2,048 one-byte NOPs writing a listing to `/dev/full`, the parent reported byte 0x400 and the streamed decoder reported 0x500. In assembly mode the streamed decoder reported 0x800. For 1,279 NOPs followed by a truncated VEX prefix, the parent reported an output failure at 0x400. The old PR head instead reported the later truncated instruction at 0x4ff.

Commit `539898c25` retains the 256-record working set and flushes at the original 1,024-instruction output boundary. The decoder completes the current logical group when a write fails, preserving its byte offset and diagnostic precedence.

Inputs at 21 lengths and three truncations were run in listing and assembly modes. The comparison covers regular output, `/dev/full` and a closed pipe with default and ignored SIGPIPE. It checks exit status or signal, the output digest and the complete diagnostic. In the local build, the previous PR head matched 424 of 504 outcomes and the fix matched 504 of 504. All 15 permanent CLI expectations passed on the PR parent and the fix. The previous head failed the two new expectations. The native complete-command measurements run separately. Run `CC=clang python3 reproduce.py /path/to/buster /path/to/output` from the extracted archive to rerun the comparison.

[Counter samples, output comparisons, tests and measurement scripts](failed-listing-output-and-truncation.tar.xz)

## Submitted output-failure fix on the 9700X

The full Release build of `539898c25531983d35474fd680a06018efdb5d66` reproduced all 504 parent outcomes across file, closed-pipe and failed-device output. The previous submitted commit reproduced 424. The native suite passed 113,317 checks, all 516 guarded cases, all 15 CLI expectations and 7,290,722 guarded formatter capacities. GNU objdump and reassembly independently matched 13,319 catalogue instructions and 10,001 generated instructions. Complete-command timings on the same commit are separate.

[Counter samples, output comparisons, tests and measurement scripts](submitted-listing-native-error-order.tar.xz)

## Complete listings with the submitted output-error fix

The decoder and output-error fix at `539898c25531983d35474fd680a06018efdb5d66` were compared with the decoder integration parent. Each exclusive 9700X round ran two executable copies per alias and five complete commands per copy on the same core. Each table entry is the median across five rounds. All three short and repeated inputs use the standard CLI listing.

| Workload | Elapsed time | User cycles | Unchanged baseline alias, cycles | Unchanged candidate alias, cycles |
| --- | ---: | ---: | ---: | ---: |
| Short Lua VM | +5.687% | +2.364% | +1.757% | +5.096% |
| Short Lua code generator | +4.045% | +1.560% | -0.420% | -2.596% |
| Short Lua table | +7.860% | +8.932% | +0.026% | +0.272% |
| Repeated Lua VM | -7.170% | -7.396% | +0.453% | +0.457% |
| Repeated Lua code generator | -10.780% | -11.005% | -0.147% | +0.045% |
| Repeated Lua table | -10.220% | -10.949% | +0.086% | +0.091% |

[Counter samples, output comparisons, tests and measurement scripts](submitted-output-order-listing-clocks.tar.xz)

## Preserving original write boundaries in short listing processes

The decoder and ModR/M formatter were combined with the integration parent’s original 1,024-record output loop, preserving its error and flush order. A second set tried reading regular inputs up to 16 KiB into a local buffer, with the original mapping for other inputs. All five variants reproduced 504 reference exit-status and stream outcomes, both GNU objdump/reassembly suites (13,319 catalogue encodings and 10,001 generated encodings), all 113,317 native decoder checks and all six real listing and assembly streams.

The measurements use five separately locked rounds on one 9700X core, comparing the programs as complete CLI invocations with two copies of each executable label. Each pair gives elapsed time / user cycles relative to the decoder integration parent.

| Input | Original output loop | Specialized output | Prefaulted input map | Both changes | Bounded read |
| --- | ---: | ---: | ---: | ---: | ---: |
| Short Lua VM | +1.175% / -4.483% | -0.678% / -6.608% | -1.162% / -7.719% | +0.615% / -7.139% | -1.633% / -9.631% |
| Short Lua code generator | -2.878% / -10.265% | -6.116% / -13.861% | -5.188% / -13.869% | -6.326% / -14.651% | -2.535% / -9.299% |
| Short Lua table | +3.680% / -1.004% | +3.359% / -0.304% | +2.709% / -3.283% | +4.570% / -1.572% | +3.888% / -0.979% |
| Repeated Lua VM | -24.609% / -25.122% | -25.097% / -25.669% | -24.690% / -25.303% | -24.727% / -25.510% | -24.774% / -25.267% |
| Repeated Lua code generator | -27.344% / -28.080% | -28.035% / -28.759% | -27.418% / -28.164% | -27.859% / -28.641% | -27.511% / -28.152% |
| Repeated Lua table | -27.974% / -29.249% | -28.367% / -29.882% | -27.984% / -29.516% | -28.406% / -29.673% | -27.929% / -29.408% |

[Counter samples, output comparisons, tests and measurement scripts](original-boundary-short-input.tar.xz)

## Two-operand decoder call sizes and complete project compilations

Both two-operand catalogue formatter experiments were compared to the historical scalar decoder in five instruction streams at 86 call counts, from 1 through 1,024. Median paired ratios cover three locked rounds. Each implementation met or beat the scalar reference in every comparison on both nanoseconds and core cycles per instruction.

| Implementation | Cases | Largest time ratio | Largest cycle ratio |
| --- | ---: | ---: | ---: |
| pairs | 430/430 | 0.95459 | 0.95454 |
| rotated | 430/430 | 0.95667 | 0.95569 |

Both experimental compilers matched the integration parent on all 2,742 project objects and both compiler streams. Five locked rounds measured four complete compilations per executable alias, with two aliases for each compiler. Each cell gives the median paired change in elapsed time / user cycles. The complete short Lua table listing previously took 3.961% longer with the paired formatter and 3.132% longer with the rotated table.

| Project | Paired formatter | Paired formatter with rotated table |
| --- | ---: | ---: |
| tier0-lua | +0.032% / -0.088% | -0.219% / -0.217% |
| tier0-sqlite | +0.100% / -0.025% | +1.110% / -0.229% |
| tier0-musl | -0.107% / -0.380% | -0.010% / +0.012% |
| tier1-lua | +0.142% / +0.107% | +0.164% / +0.085% |
| tier1-sqlite | +0.186% / +0.031% | +0.113% / -0.011% |
| tier1-musl | -0.340% / -0.448% | -0.435% / -0.405% |

[Counter samples, output comparisons, tests and measurement scripts](two-operand-decoder-and-projects.tar.xz)
