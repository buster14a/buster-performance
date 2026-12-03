# Buster overnight compiler qualification, December 2–3, 2026

The final heads of 16 independently submitted compiler PRs were tested together against main `a86d7d8aaef9a7c14763f084865cd48491c21cd7`. Their long xxHash workload improved from 294.948 to 90.105 ms (3.27×) on the locked Ryzen 7 9700X. SQLite’s JSON workload improved from 4.881 to 4.715 ms. SQLite’s broader verified speedtest moved from 122.148 to 122.330 ms. The short xxHash control exposed a regression in the initial small-record copy change. A revision to that PR reduced the combined short-hash median from 11.717 to 8.453 ms, against main’s 8.106 ms in the same series.

The reconstruction applies each final PR diff in numerical order to one live main revision and verifies Git tree `5645f729344140853e4b4baa1e3223ef3e5fde72`. A fresh worktree reproduced that tree without manual resolutions. The combined build was used for qualification only. [Final PR heads](series.json) · [Reconstruct the final tree](reconstruct.sh)

## Final whole-program results

| Workload | Main median (ms) | Combined median (ms) | Identical main copy (ms) | Main user instructions | Combined user instructions |
| --- | ---: | ---: | ---: | ---: | ---: |
| build-sqlite | 13.678 | 13.777 | 13.717 | 155,868,437 | 156,174,766 |
| build-sqlite-debug | 15.655 | 15.707 | 15.666 | 174,010,668 | 174,302,964 |
| build-lua | 43.170 | 43.632 | 43.199 | 347,404,012 | 347,364,790 |
| lua-run | 16.766 | 16.995 | 16.907 | 272,924,724 | 270,333,768 |
| sqlite-run | 4.881 | 4.715 | 4.916 | 100,117,412 | 94,477,532 |
| speedtest | 122.148 | 122.330 | 121.532 | 1,672,910,391 | 1,673,708,981 |
| hash-long | 294.948 | 90.105 | 294.864 | 1,539,495,182 | 1,075,805,150 |

Lua’s lexer workload retired 2.59 million fewer instructions and its median moved from 16.766 to 16.995 ms. Building the 33 Lua units moved from 43.170 to 43.632 ms. SQLite’s plain compile moved from 13.678 to 13.777 ms. These end-to-end results quantify the improvements and tradeoffs at the final heads. [273 final samples](final/benchpress/samples.tsv) · [Raw counters and results](final/benchpress/perf.txt.gz) · [CPU state](final/benchpress/host-load.txt.gz) · [Artifacts](final/benchpress/artifacts.tsv)

| Final emitted object or set | Main object bytes | Final object bytes | Main .text | Final .text |
| --- | ---: | ---: | ---: | ---: |
| SQLite, plain | 1,449,024 | 1,441,696 | 959,654 | 956,276 |
| SQLite with DWARF | 2,211,136 | 2,186,720 | 959,654 | 956,276 |
| 33 Lua objects | 585,584 | 575,520 | 255,489 | 254,279 |
| xxHash SSE2 | 42,352 | 41,776 | 24,044 | 23,494 |

The plain SQLite object shrank by 7,328 bytes and the debug object shrank by 24,416. The 33 Lua objects shrank by 10,064 bytes in total. [Final sections and hashes](final/sections.tsv)

## Before the small-record revision

The first combined tree was `85d9bd2d6640ded2431ac33412d2832deade801e`. It used the first revision of PR #4043 and the same 15 other heads. [Original heads](original-series.json)

| Workload | Main median (ms) | Combined median (ms) | Identical main copy (ms) | Main user instructions | Combined user instructions |
| --- | ---: | ---: | ---: | ---: | ---: |
| build-sqlite | 13.715 | 13.851 | 13.749 | 155,868,438 | 156,173,714 |
| build-sqlite-debug | 15.697 | 15.583 | 15.693 | 174,010,676 | 174,301,912 |
| build-lua | 43.066 | 43.595 | 43.332 | 347,403,695 | 347,361,688 |
| lua-run | 17.199 | 16.719 | 16.895 | 272,887,010 | 270,323,134 |
| sqlite-run | 4.931 | 4.539 | 4.918 | 100,117,403 | 94,477,523 |
| speedtest | 121.592 | 122.148 | 121.876 | 1,672,910,388 | 1,673,708,950 |
| hash-long | 295.026 | 87.843 | 294.875 | 1,539,495,190 | 1,075,804,958 |

Lua was built with API checks enabled from all 33 C translation units used by its interpreter, including the CLI. The whole-program lexer workload parsed generated Lua source exercising its token classes. The SQLite query workload repeatedly evaluated JSON expressions. Main’s speedtest used a memory database, size 8, its main workload and verification. All runtime samples checked the result. Both SQLite modes and all 33 Lua objects used the tape backend. The three build cases checked the SHA-256 of every output. [Compiler invocations](compile.sh) · [Lua lexer and SQL query sources](https://github.com/buster14a/buster-performance/tree/07326727c18a316b05d2ad0946f039d1bdb35892/docs/measurements/tape-sparse-case-groups-2026-12-03) · [xxHash workload and independent scalar oracle](https://github.com/buster14a/buster-performance/tree/586e0f90d3a6199f437c5c944e2a83c396fed947/docs/measurements/tape-vector-addressing-2026-12-03)

| Emitted object or set | Main object bytes | Combined object bytes | Main .text | Combined .text |
| --- | ---: | ---: | ---: | ---: |
| SQLite, plain | 1,449,024 | 1,441,680 | 959,654 | 956,260 |
| SQLite with DWARF | 2,211,136 | 2,186,704 | 959,654 | 956,260 |
| 33 Lua objects | 585,584 | 575,520 | 255,489 | 254,279 |
| xxHash SSE2 | 42,352 | 41,584 | 24,044 | 23,286 |

The debug SQLite object’s line table shrank from 108,946 to 91,858 bytes. Its string section shrank from 32,532 to 29,307 bytes. Lua’s string sections fell from 23,932 to 15,154 bytes in total. [Object counts and SHA-256](sections.tsv) · [Section reader](sections.py)

Each native compiler was a Release znver5 build. All builds, program preparation and observations acquired the project’s exclusive 9700X lock. Each of the seven workloads had one warmup and 12 measured observations for each of the three sides. All six orders ran twice. The main-copy control was byte-identical to main. The child ran pinned to CPU 2 under the performance governor. The timer measured fork-to-wait on CLOCK_MONOTONIC_RAW. User-mode perf counts include the common timer. The Lua build measured its sequential 33-file shell command, including process launches. The single-file SQLite builds measured the compiler process. All compile samples wrote fresh tmpfs output. [273 verified samples](benchpress/samples.tsv) · [Perf counters and results](benchpress/perf.txt.gz) · [Host load](benchpress/host-load.txt.gz) · [Artifact hashes](benchpress/artifacts.tsv) · [Timer](benchpress/timed-child.c)

## Individual pull requests

The following results come from comparisons of each pull request with its own base. They are separate from the combined measurements above.

| Pull request | Change | Individual result |
| --- | --- | --- |
| [#4034](https://github.com/buster14a/buster/pull/4034) | Share final function epilogues | SQLite lost 2,850 text bytes. Its verified speedtest moved from 121.132 to 121.511 ms. [Evidence](https://github.com/buster14a/buster-performance/tree/bf09389ee0587c4aa984efc5d376ed39ee024e3d/docs/measurements/tape-final-return-2026-12-03) |
| [#4039](https://github.com/buster14a/buster/pull/4039) | Reserve ELF strings for emitted symbols | 65,536 unused declarations required 4,096 reserved bytes, down from 8,392,704. All 21 object pairs matched. [Evidence](https://github.com/buster14a/buster-performance/tree/5309ce02bb14893d0605a9eae740e2a8d5897b12/docs/measurements/tape-elf-symbol-names-2026-12-03) |
| [#4040](https://github.com/buster14a/buster/pull/4040) | Resolve forward assembler aliases | 16,384 forward aliases assembled in 10.472 ms, down from 341.978 ms. The ELF matched. Small musl strtol retired 0.51% more instructions. [Evidence](https://github.com/buster14a/buster-performance/tree/aa4103da6bc67332c2d84a9ea79abc767d56a34f/docs/measurements/assembler-forward-aliases-2026-12-03) |
| [#4041](https://github.com/buster14a/buster/pull/4041) | Compact DWARF line advances | SQLite lost 17,047 debug-line bytes. Fresh Btrfs output improved, while alternately overwriting different-sized objects at one compressed pathname regressed from 15.916 to 30.208 ms. [Evidence](https://github.com/buster14a/buster-performance/tree/295a85f0f80678b73277fc62e9df42e0cc1a0643/docs/measurements/tape-dwarf-line-advances-2026-12-03) |
| [#4042](https://github.com/buster14a/buster/pull/4042) | Select packed SSE shuffles | A matrix transpose ran 2.18× as fast and a channel permutation ran 3.60× as fast. All 4,096 masks were checked. [Evidence](https://github.com/buster14a/buster-performance/tree/47f29da9cc21813b7b95d4e7302312a57091011e/docs/measurements/tape-packed-shuffles-2026-12-03) |
| [#4043](https://github.com/buster14a/buster/pull/4043) | Copy small records in unaligned chunks | Final 64-byte merge and gather ran 1.30× and 1.38× as fast. Long xxHash ran 2.99× as fast. Short xxHash moved from 8.106 to 8.492 ms after a refinement. [Evidence](https://github.com/buster14a/buster-performance/tree/972681f525e986c2d68bf9d03bf84916353f1fbd/docs/measurements/tape-record-copies-2026-12-03/refined) |
| [#4044](https://github.com/buster14a/buster/pull/4044) | Avoid a redundant pass over discarded unwind information | Zstandard’s link revisited 391 records, down from 847. Its arena fell from 71,488 to 48,080 bytes. The ordinary link moved from 1.171 to 1.212 ms. [Evidence](https://github.com/buster14a/buster-performance/tree/2d58a3c877f25b07fe588ccebe5510a0004b288b/docs/measurements/foreign-gc-dead-unwind-2026-12-03) |
| [#4045](https://github.com/buster14a/buster/pull/4045) | Use target-enabled POPCNT | The gnulib workload ran 1.32× as fast and glibc ran 1.34× as fast. Eight target configurations were checked. [Evidence](https://github.com/buster14a/buster-performance/tree/d1ff440a935ec120c5650824a2ffe54a289e95c8/docs/measurements/tape-target-popcount-2026-12-03) |
| [#4046](https://github.com/buster14a/buster/pull/4046) | Place zero-initialized definitions in BSS | The 8 MiB zero-initialized object shrank from 8,390,520 to 1,912 bytes. Compilation improved from 3.575 to 0.514 ms. [Evidence](https://github.com/buster14a/buster-performance/tree/cb7e1cf013adffbd1ebe3bfd9d5bbc2a7dd06078/docs/measurements/tape-zero-storage-2026-12-03) |
| [#4047](https://github.com/buster14a/buster/pull/4047) | Group sparse switch cases with common destinations | SQLite JSON improved from 4.884 to 4.486 ms. Lua’s lexer retired 2.46 million fewer instructions with nearly flat elapsed time. [Evidence](https://github.com/buster14a/buster-performance/tree/07326727c18a316b05d2ad0946f039d1bdb35892/docs/measurements/tape-sparse-case-groups-2026-12-03) |
| [#4048](https://github.com/buster14a/buster/pull/4048) | Inline fixed-width memory equality | glibc masks ran 1.30–1.45× as fast. Mixed Git Tier 0 ran 1.15× as fast, while mixed Git Tier 1 moved from 1.458 to 1.488 ms. [Evidence](https://github.com/buster14a/buster-performance/tree/2e122b0d5dd1938d6b3cbd35255bdbc8363289cb/docs/measurements/bounded-memcmp-equality-2026-12-03) |
| [#4049](https://github.com/buster14a/buster/pull/4049) | Repair direct 128-bit comparison and calling conventions | The IPv6 interval workload went from 212,099 wrong results to zero. Corrected direct execution took 20.961 ms. The correct Tier 0 and Tier 1 alternatives took 15.422 and 11.382 ms. [Evidence](https://github.com/buster14a/buster-performance/tree/5af11f975a9eac88aba4cbe2a92e61706bca2381/docs/measurements/direct-wide-comparisons-2026-12-03) |
| [#4050](https://github.com/buster14a/buster/pull/4050) | Reuse repeated string literals | Lua’s 33 API-check objects used 15,154 string bytes, down from 23,932. Repeated-string compilation improved from 3.138 to 2.718 ms, while all-unique compilation moved from 3.120 to 3.290 ms. [Evidence](https://github.com/buster14a/buster-performance/tree/c5ed3db99d3d9858e120a30c3694825671dc10b9/docs/measurements/tape-literal-pooling-2026-12-03) |
| [#4051](https://github.com/buster14a/buster/pull/4051) | Lower unsigned constant division with reciprocals | gnulib integer formatting ran 2.64× as fast and Git base85 ran 1.54× as fast. SQLite text grew 240 bytes. [Evidence](https://github.com/buster14a/buster-performance/tree/b85c0a36f8eae924087c523086454f0457524737/docs/measurements/tape-unsigned-reciprocals-2026-12-03) |
| [#4052](https://github.com/buster14a/buster/pull/4052) | Index named files in tape debug builds | 16,384 file names compiled in 15.342 ms, down from 659.663 ms, with byte-identical output. Marked SQLite moved from 15.796 to 15.735 ms. [Evidence](https://github.com/buster14a/buster-performance/tree/76a931bffae03cbd92d85bcc42fd0b67d259060f/docs/measurements/tape-debug-file-index-2026-12-03) |
| [#4054](https://github.com/buster14a/buster/pull/4054) | Encode vector addresses directly | xxHash SSE2 lost 276 text bytes. Long hashing retired 341.36 million fewer instructions. Its elapsed time was 294.702 → 295.504 ms. [Evidence](https://github.com/buster14a/buster-performance/tree/586e0f90d3a6199f437c5c944e2a83c396fed947/docs/measurements/tape-vector-addressing-2026-12-03) |

## Which changes affected xxHash

Each of the 16 independent PR heads and each distinct original base compiled the complete upstream xxHash 0.8.3 SSE2 library. Every object passed its 49,948 upstream sanity checks. On this input only the shared epilogues, small record copies and direct vector memory operands changed .text. The original bases produced identical .text. The packed SSE shuffle PR emitted byte-identical machine code on this input. [Per-compiler hashes](xxhash/objects.tsv)

Three six-way, counterbalanced series on the locked 9700X isolated the effects. In each, a Williams square covered every position and predecessor once per six rounds. The six orders ran twice, with a warmup for each variant. All 12 seeded long hashes and all 65,536 short hashes were checked for each observation. The short and long inputs were identical to the independent vector-addressing qualification. The three series contain 468 observations including warmups. [Samples](xxhash/samples.tsv) · [Native executables](xxhash/artifacts.tsv) · [Raw counters and output](xxhash/raw-perf.txt.gz) · [Host load](xxhash/host-load.txt.gz)

| Comparison in the final series | Main | Original record PR | Final record PR | Original combined | Final combined | Identical main copy |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Long hashes, median ms | 294.883 | 96.721 | 98.526 | 89.537 | 90.231 | 294.993 |
| Short hashes, median ms | 8.106 | 11.779 | 8.492 | 11.717 | 8.453 | 8.200 |

The standalone vector-address revision retired 341 million fewer instructions on long hashes and took 295.908 ms against main’s 294.881 ms in the first six-way series. The original small-record PR alone took 96.759 ms against 295.056 ms in the second series. Together with the direct-address PR it took 90.139 ms. In short hashes the integer pair returned from multiplication had been stored in two words and then reloaded with one wide move. Keeping the split local pair scalar recovered most of that short-input cost. The final six-way measurement still places the combined short path 4.3% above main. [Original and final generated helper](https://github.com/buster14a/buster-performance/blob/972681f525e986c2d68bf9d03bf84916353f1fbd/docs/measurements/tape-record-copies-2026-12-03/refined/fold64.s) · [All per-series medians](xxhash/medians.md)

## Upstream Zstandard

We compiled the portable single-threaded C library from Zstandard 1.5.7. Each of the 30 C sources used the normal Buster tape compiler entry point. Five emitted tape objects and 25 used its full fallback, identically on both revisions. Four objects changed. Total ELF size fell from 1,352,648 to 1,349,192 bytes, and .text shrank from 927,137 to 927,005 bytes. The stock amalgamator also built a single-file version. It took the full fallback and produced identical objects. All 30 final objects matched the corresponding objects from the earlier combined snapshot. [Pinned Zstandard source](https://github.com/facebook/zstd/tree/f8745da6ff1ad1e7bab384bd1f9d742439278e99) · [Per-object modes, sizes and hashes](zstd/objects.tsv) · [Library build](zstd/compile-library.sh)

The stock upstream image round trip compressed 32,768 bytes to 3,123 and checked every output byte. On the 9,507,037-byte SQLite amalgamation, the main and combined libraries produced exactly the same 2,431,902-byte level-three frame as Clang 23.1.4. Each decompressed every byte back to the source. The system zstd decoder reproduced its original SHA-256. The frame SHA-256 is `237fd04612ef016362a2a7737f7b3514264a30f83b436901b3d32819a430b508`. [Driver](zstd/codec.c) · [Upstream image test and independent replay](zstd/check.sh)

| Final Zstandard workload | Main median ms | Combined median ms | Identical main copy ms | Main user instructions | Combined user instructions |
| --- | ---: | ---: | ---: | ---: | ---: |
| build-zstd | 1453.816 | 1447.809 | 1462.080 | 17,314,044,952 | 17,320,424,614 |
| compress | 78.018 | 77.538 | 77.891 | 1,567,218,585 | 1,567,218,620 |
| decompress | 22.141 | 22.102 | 22.083 | 625,863,078 | 625,863,114 |

The generated codec retired essentially the same number of instructions on the two revisions. The 30-file build includes all 30 compiler launches. Each side used identical compiler arguments and compared every object SHA-256 to the independent build. [117 final samples](zstd/final/samples.tsv) · [Raw counters](zstd/final/perf.txt.gz) · [Host load](zstd/final/host-load.txt.gz) · [Earlier combined controls](zstd/benchpress/samples.tsv)

## Correctness and reproduction

The final combined compiler built SQLite 3.53.2’s normal Tcl testfixture with Clang, Tier 0, Tier 1 and tape. The tape path produced 85 of the 86 testfixture objects, including the amalgamation. All four executables passed the repository’s pinned 1,215 upstream scripts, 45,561 tests each. Nine additional upstream SQLite CLI tests and four SQL scripts agreed across all four compilers. SQLite speedtest verified `1473994 1817f6a4d60b352d56d67c322d0a479e4e14eecc3ce68b3a`.

The full Lua 5.4.8 API-check interpreter built from 33 tape objects. Both native interpreter builds passed Lua’s upstream portable suite and 131,072 API round trips, with checksum 8,623,489,024. Both xxHash libraries passed 49,948 upstream sanity cases. Ordinary and sanitizer compilers passed the guarded record-copy checks, the long and short independent xxHash checks, and the updated tape suite of 123 programs at four window sizes, 208 intentional refusals, 131 DWARF comparisons and eight live GDB stops. [Lua 5.4.8](https://www.lua.org/ftp/lua-5.4.8.tar.gz) · [Lua upstream tests](https://www.lua.org/tests/) · [API workload](https://github.com/buster14a/buster-performance/blob/c5ed3db99d3d9858e120a30c3694825671dc10b9/docs/measurements/tape-literal-pooling-2026-12-03/lua-api.c)

The final sanitizer build additionally passed 1,974,427 integrated assembler checks, including 160 GCC and Clang assembly files assembled against GNU as, linked and executed. It passed 2,202,117 builtin checks, 1,523,125 Tier 1 selection checks, 393,251 emission checks, 298 direct-compiler tests, the foreign object/linker cross-checks and Clang SysV calling-convention checks. The optional GCC 15-or-newer ABI cross-check was skipped locally because this host provides GCC 14. The project’s separate, hosted check matrix ran per PR. [Signed commit records](signoffs.tsv)

To reproduce the combined source, run `bash reconstruct.sh /absolute/buster /absolute/new-worktree`. Build the main and combined executables with Buster’s pinned toolchain. Use LLVM 23.1.4, frozen corpus `preprocessor-391e729af658`, SQLite 3.53.2, Lua 5.4.8 and xxHash 0.8.3 revision `e626a72bc2321cd320e953a0ccf1584cad60f363`. Supply `BUSTER_FROZEN_CORPUS`, `LUA_SRC` and `XXHASH_SRC` as absolute paths, then use `bash compile.sh /absolute/compiler sqlite out.o`, `sqlite-debug`, `xxhash` or `lua` with a directory for the 33 objects. The two generated binaries in each runtime comparison use the same driver compiled with pinned Clang. Zstandard’s build and codec replay take the same frozen corpus and its upstream source path in `ZSTD_SRC`. Its complete 30-object builds use `compile-library.sh` once for each Buster binary and for the reference Clang binary before running `check.sh`. [Compile script](compile.sh) · [Zstandard 1.5.7](https://github.com/facebook/zstd/tree/f8745da6ff1ad1e7bab384bd1f9d742439278e99)

Two earlier campaign PRs closed before this final set. The label lookup had an equivalent implementation merged by another contributor. The signed power-of-two tape division PR was closed while the campaign lacked the required native evidence. They are excluded from the measurements above. [Label lookup](https://github.com/buster14a/buster/pull/4019) · [Signed division](https://github.com/buster14a/buster/pull/4027)

The first combined tape executable also passed all 1,451 scripts in SQLite’s full permutation, 1,031,266 checks. The Clang reference’s large index creation initially exhausted its memory-backed scratch space. That script passed on disk. Four fault-injection scripts count allocations made for the working path. A Clang replay on the same filesystem with matched path lengths reproduced those counts. Every script had zero errors, and the per-script counts matched under the repository’s rule that `crash.test` has a random count. [Per-script results](original-sqlite-full.tsv.gz) · [Comparator](compare-sqlite.py) · [Final compiler suite results](correctness.tsv)

Two unrelated checker PRs landed after the timed comparisons. All 16 final patches also applied without manual resolution to morning main `8652fde9418d4ec593f987a4318ab5978213db66`, producing tree `e3409b0f48fee25acff2fd48ef585562e0833e13`. All reported timings use the pinned comparison revision recorded for their series. [Morning main](https://github.com/buster14a/buster/commit/8652fde9418d4ec593f987a4318ab5978213db66) · [Final PR check totals](pull-request-checks.tsv)


## Morning checkpoint

The final combined tape, Tier 0 and Tier 1 compilers passed the required 1,215-script suite against Clang. We extended it with scripts from the full 1,451-script SQLite permutation and compared every completed script’s result, error count and test count. For the identical Tier 0 executables, the SHA-256 verified that the original and refined builds emitted the same binary. The reference repeated the four path-dependent fault-injection scripts on disk. A concurrent temporary-volume exhaustion interrupted part of the extended run. SQLite’s retest command reran affected tape cases after scratch space was released. The published per-script file distinguishes qualified cases from remaining work. [Final per-script status](final/sqlite-scripts.tsv.gz)

| Final mode | Verified upstream scripts | Passed checks in those scripts | Scripts left |
| --- | ---: | ---: | ---: |
| tape | 1,451 | 1,031,251 | 0 |
| tier1 | 1,301 | 264,552 | 150 |
| tier0 | 1,345 | 513,931 | 106 |

The combined source on morning main `8652fde94` passed the tape suite, DWARF/GDB checks, the 13 SQLite CLI inputs, the guarded copies and all 49,948 upstream xxHash sanity cases. The xxHash library matched the earlier final object byte for byte. The 16 changes also applied cleanly at the later main revision `546be525b005ac92bb133598e9149b81cc3e51b7`, producing Git tree `4bf6cbe0ca6eaaa61041cde57411ecab20becd9a`. All 16 PRs remained open. Across their final heads GitHub recorded 357 successful and 334 skipped checks, zero failures and no submitted reviews at the checkpoint.

---
Agent session: 6b10a339-cc48-83eb-b530-cc5ac6960050 (Codex thread ID, no share URL is exposed)
Model: OpenAI / GPT-6
