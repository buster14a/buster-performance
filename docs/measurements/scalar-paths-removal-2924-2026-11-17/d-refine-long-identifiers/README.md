# Long and escaped C identifiers

## Physical spellings, collisions and per-size costs

On revision `953e6bd22`, an atomic counter shared by the driver and its children recorded deferred calls to the long or escaped identifier interner during preprocessing. The rows distinguish repeated hits and new records. Splice, universal-character-name (UCN) and trigraph columns can overlap. The fixture contains identifiers at fifteen source lengths with ordinary, spliced and escaped spellings. The window run used trigraphs and a 64-byte window.

| Command | Hits | Inserts | Failures | Plain | With splice | With UCN | With trigraph |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| default-lua | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| default-sqlite | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| default-musl | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| default-fixture | 142 | 136 | 0 | 143 | 90 | 90 | 0 |
| trigraphs-fixture | 146 | 138 | 0 | 104 | 135 | 90 | 45 |
| window-fixture | 146 | 138 | 0 | 104 | 135 | 90 | 45 |

Both experimental interners find escape starts in bounded 64-byte packets and confirm the suffix of a bucket match after its twelve-byte prefix has compared equal. The second folds each plain packet into the existing identifier hash as it searches. The driver tests six spelling generators at ninety physical lengths up to 65,536. Shorter inputs may have insufficient space for the requested escape. The insert batch starts with an empty table. Very short generated keys can repeat within it. The repeated-hit loop runs on the populated table. Each cell uses the median of three seed ratios of seven-sample median tick counts on the Ryzen 7 9700X.

| Interner | Generator | Hits at or below parent | Hits from 64 bytes | Median ratio from 64 | Insert batches at or below parent | Inserts from 64 bytes | Median ratio from 64 |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Separate hash | Plain name | 89/90 | 26/26 | 0.2621 | 89/90 | 26/26 | 0.2845 |
| Separate hash | Line splice | 84/90 | 23/26 | 0.7934 | 82/90 | 23/26 | 0.7768 |
| Separate hash | Numeric UCN | 89/90 | 26/26 | 0.7783 | 89/90 | 26/26 | 0.7427 |
| Separate hash | Trigraph splice | 87/90 | 24/26 | 0.7209 | 88/90 | 25/26 | 0.6945 |
| Separate hash | Named UCN | 36/90 | 0/26 | 1.1208 | 35/90 | 0/26 | 1.1216 |
| Separate hash | Spliced numeric UCN | 89/90 | 26/26 | 0.7666 | 90/90 | 26/26 | 0.7194 |
| Hash during first scan | Plain name | 90/90 | 26/26 | 0.1167 | 90/90 | 26/26 | 0.1232 |
| Hash during first scan | Line splice | 86/90 | 23/26 | 0.7839 | 86/90 | 23/26 | 0.7609 |
| Hash during first scan | Numeric UCN | 90/90 | 26/26 | 0.7729 | 90/90 | 26/26 | 0.7376 |
| Hash during first scan | Trigraph splice | 88/90 | 24/26 | 0.7114 | 88/90 | 24/26 | 0.6820 |
| Hash during first scan | Named UCN | 37/90 | 0/26 | 1.1166 | 37/90 | 0/26 | 1.1143 |
| Hash during first scan | Spliced numeric UCN | 90/90 | 26/26 | 0.7586 | 90/90 | 26/26 | 0.7211 |

For each implementation a separate check covered 39,843 guarded names and forced hash collisions. The C17 and C23 preprocessor fixtures compared 1,536 expanded macro uses in four dialect/trigraph configurations with Clang and four Buster window settings. Three seeds of the native refinement tests passed for each candidate. The mutation receipts cover a changed canonical byte, both ends of the suffix comparison, the length mixed into the hash and an incorrect copy of a plain byte.

[Counter samples, output comparisons, tests and measurement scripts](long-identifier-census-and-readers.tar.xz)

## Physical scanning and prefix reuse for named escapes

The physical Unicode name reader copies ordinary runs in bounded packets. In the second build the UCN parser also passes the already consumed prefix to the reader. The strict and loose lookup contract is the same. Both changes include the earlier collision-checked packet interner. Three locked 9700X sweeps covered each spelling at 90 lengths up to 65,536 bytes.

| Reader | Generator | Hits passing | Hits from 64 | Median from 64 | Inserts passing | Inserts from 64 | Median from 64 |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Bounded name scan | Plain | 90/90 | 26/26 | 0.1163 | 90/90 | 26/26 | 0.1236 |
| Bounded name scan | Splice | 87/90 | 24/26 | 0.8390 | 88/90 | 24/26 | 0.8369 |
| Bounded name scan | Numeric escape | 90/90 | 26/26 | 0.7916 | 90/90 | 26/26 | 0.7735 |
| Bounded name scan | Trigraph splice | 87/90 | 23/26 | 0.7634 | 87/90 | 23/26 | 0.7552 |
| Bounded name scan | Named escape | 37/90 | 0/26 | 1.0863 | 37/90 | 0/26 | 1.0835 |
| Bounded name scan | Spliced numeric escape | 90/90 | 26/26 | 0.7538 | 90/90 | 26/26 | 0.7097 |
| Reuse parsed prefix | Plain | 90/90 | 26/26 | 0.1156 | 90/90 | 26/26 | 0.1238 |
| Reuse parsed prefix | Splice | 87/90 | 24/26 | 0.8318 | 87/90 | 24/26 | 0.8196 |
| Reuse parsed prefix | Numeric escape | 90/90 | 26/26 | 0.7919 | 90/90 | 26/26 | 0.7742 |
| Reuse parsed prefix | Trigraph splice | 87/90 | 23/26 | 0.7578 | 87/90 | 23/26 | 0.7438 |
| Reuse parsed prefix | Named escape | 37/90 | 0/26 | 1.0849 | 37/90 | 0/26 | 1.0786 |
| Reuse parsed prefix | Spliced numeric escape | 90/90 | 26/26 | 0.7435 | 90/90 | 26/26 | 0.7148 |

Each build passed 39,843 guarded spelling and collision checks. Another 400,000 direct reader comparisons covered output bytes, consumed positions, declared name length and bounded output, with each end against a protected page. Each release build passed three refinement seeds and four lexer modes with 200,000 fuzz cases requested per mode. The compiler and Clang agreed on 1,536 macro expansions in each language/trigraph configuration.

[Counter samples, output comparisons, tests and measurement scripts](physical-name-packets.tar.xz)

## Vector normalization of loose Unicode names

Both implementations form a loose Unicode name key in 64-byte packets. They uppercase ASCII letters, omit spaces and underscores, and omit a hyphen only if a physical ASCII letter or digit lies on each side, including at packet boundaries. One compresses directly to memory. The other compresses in a register and stores the active prefix.

All 35,832 catalogue entries, 840,000 guarded normalized keys and 573,312 strict and loose name lookups matched the original. The full interner passed 39,843 guarded identifier and collision checks per build. The native refinement suite passed three seeds and the lexer passed 200,000 fuzz cases in each of four modes per build. Both builds also agreed with Clang on 1,536 macro expansions in four language and trigraph combinations.

The full interner benchmark measured six spellings at 90 source lengths in three interleaved rounds on the 9700X. Both variants met the parent for all named-escape hit and insertion cells. Five repeated-hit and five insertion cells still lost across physical and trigraph splices. Each row gives counts at or below the parent, the median across widths and the largest ratio with its byte width.

| Build | Spelling | Hits | Median | Largest (bytes) | Insertion batches | Median | Largest (bytes) |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| compname | plain | 90/90 | 0.26825 | 0.91537 (1) | 90/90 | 0.33137 | 1.00000 (1) |
| compname | splice | 87/90 | 0.80531 | 1.04638 (16384) | 87/90 | 0.77911 | 1.03243 (65536) |
| compname | numeric UCN | 90/90 | 0.81273 | 0.95045 (16384) | 90/90 | 0.76396 | 1.00000 (1) |
| compname | trigraph splice | 88/90 | 0.75370 | 1.04227 (65536) | 88/90 | 0.72829 | 1.01371 (65536) |
| compname | named UCN | 90/90 | 0.68218 | 0.91584 (1) | 90/90 | 0.68299 | 1.00000 (1) |
| compname | spliced numeric UCN | 90/90 | 0.78647 | 0.95241 (8192) | 90/90 | 0.72259 | 0.96296 (1) |
| packname | plain | 90/90 | 0.27013 | 0.92009 (1) | 90/90 | 0.33156 | 0.96296 (1) |
| packname | splice | 87/90 | 0.80355 | 1.04697 (16384) | 87/90 | 0.78271 | 1.03543 (65536) |
| packname | numeric UCN | 90/90 | 0.81593 | 0.94754 (16384) | 90/90 | 0.76351 | 1.00000 (1) |
| packname | trigraph splice | 88/90 | 0.75447 | 1.03108 (65536) | 88/90 | 0.73785 | 1.01636 (65536) |
| packname | named UCN | 90/90 | 0.70129 | 0.91820 (1) | 90/90 | 0.69980 | 1.00000 (1) |
| packname | spliced numeric UCN | 90/90 | 0.78591 | 0.95084 (8192) | 90/90 | 0.71844 | 0.96429 (1) |

[Counter samples, output comparisons, tests and measurement scripts](unicode-key-compaction.tar.xz)

## Grouped source splices and complete Unicode name lookups

Each source translation variant matched the historical key on 480,000 comparisons per pair, including malformed escapes, mixed newline forms and both guard-page placements. The full interner checked 39,843 guarded names and forced collisions per run. The 9700X timed 90 physical widths by six spelling families across three seeds. Grouping complete splices in a packet met the parent on 539 of 540 repeated-hit cells. The remaining loss was 3.86% at five bytes on a physical splice. Insertion batches also missed seven and eleven bytes.

| Build | Hits at parity or faster | Median | Largest | Insertions at parity or faster | Median | Largest |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| compactspl | 516/540 | 0.70694 | 1.23239 | 509/540 | 0.70996 | 1.22764 |
| packspl | 519/540 | 0.69471 | 1.24943 | 519/540 | 0.69679 | 1.23835 |
| runsplice | 530/540 | 0.71472 | 1.38176 | 530/540 | 0.69874 | 1.37564 |
| groupsplice | 539/540 | 0.69941 | 1.03859 | 537/540 | 0.68137 | 1.01923 |

The catalogue lookup was timed separately on four spelling families at every permitted input length, zero through 127. Each seed also checked 49,152 results against the original. The register-compression build met the original for all 512 loose-lookup and all 512 strict-lookup cells. Its direct normalization entry missed four cells.

| Entry | Build | At or below original | Median | Largest |
| --- | --- | ---: | ---: | ---: |
| Normalization | compname | 505/512 | 0.07398 | 1.51571 |
| Normalization | packname | 508/512 | 0.06618 | 1.37313 |
| Loose lookup | compname | 510/512 | 0.72088 | 1.12500 |
| Loose lookup | packname | 512/512 | 0.73832 | 1.00000 |
| Strict lookup | compname | 511/512 | 0.71438 | 1.12500 |
| Strict lookup | packname | 512/512 | 0.74215 | 1.00000 |

[Counter samples, output comparisons, tests and measurement scripts](source-splice-groups-and-lookups.tar.xz)

## Bounded storage for translated identifier spellings

The tested interner hashes literal packets during the first scan, removes complete line splices in packets, and decodes universal character names with the lexer. It compares the remainder of a candidate spelling after the bucket has matched its twelve-byte prefix. Short translated keys fit in local storage. The second variant also extracts a single physical splice directly from the loaded register.

On the locked 9700X both variants met the parent on all 540 repeated-lookup and 540 insertion cases, from zero to 65,536 physical bytes. Each cell uses the median ratio of three seeded comparisons. The fixture validated 39,843 names, protected ends and forced collisions in each run. The separate end-to-end differential checked 480,000 names across two protected boundaries. Both compilers passed three refinement seeds, four lexer modes with 200,000 fuzz inputs per mode, and Clang-backed macro comparisons for 1,536 expansions per configuration.

| Implementation | Operation | At or below parent | Median | Largest |
| --- | --- | ---: | ---: | ---: |
| stackkey | Repeated lookup | 540/540 | 0.67470 | 0.98794 |
| stackkey | Insert a batch | 540/540 | 0.63950 | 1.00000 |
| maskkey | Repeated lookup | 540/540 | 0.64383 | 0.96099 |
| maskkey | Insert a batch | 540/540 | 0.63104 | 1.00000 |

[Counter samples, output comparisons, tests and measurement scripts](bounded-key-storage.tar.xz)

## Submitted compiler outputs and source-fixture mutations

The submitted Release compiler at `23f8f0b321cdc8faaa0f2de9d452786d9e9cd1c2` matched the parent `c1d531dc1` on all 2,742 debug objects and both compiler streams. Each of Tier 0 and Tier 1 compiled 34 Lua files, one SQLite amalgamation and 1,336 musl files with one lane. On this commit all 22 selected hosted checks passed. The local compiler passed three refinement seeds and four lexer configurations, each with 200,000 fuzz inputs. Clang and the submitted preprocessor agreed on 1,536 expansions in each of 16 dialect, trigraph and window configurations.

The frozen refinement suite passed all 37 fixtures at all 64 source offsets. The mixed LFCR/CRLF fixture caught an omitted second newline. The packet-boundary trigraph fixture caught both the removal of the mask’s high bit and a lost literal prefix. Each mutation was compiled separately and the unchanged suite passed as a control. The 9700X runs the whole-process and per-width timing tests separately.

[Counter samples, output comparisons, tests and measurement scripts](submitted-identifier-objects.tar.xz)

## Numeric escapes in the longest submitted identifier

The exact sources of `23f8f0b32` and parent `c1d531dc1` each passed 39,843 guarded name and forced-collision checks per seed. On the locked Ryzen 7 9700X the 65,536-byte input with a physical line splice among the four digits of a numeric universal character name missed parity in both operations. All other 539 width-and-spelling pairs passed for both. The table uses the median of the paired cycle ratios across seeds 1, 133 and 789.

| Operation | Cases at parity | Median ratio | Largest ratio |
| --- | ---: | ---: | ---: |
| Repeated lookup | 539/540 | 0.67184 | 1.01136 |
| Insertion batch | 539/540 | 0.64465 | 1.00289 |

[Counter samples, output comparisons, tests and measurement scripts](submitted-key-exact-widths.tar.xz)

## Unicode name keys and complete catalogue lookups

Both packet implementations classify loose-name separators and fold ASCII case together. Across the length and spelling sweep, the table-based version reached parity on every complete lookup in both modes. Canonical key construction alone still exceeded parity in four of 512 cases for each candidate. Ratios use three seeds on the locked 9700X.

| Method | Operation | Cases at parity | Median ratio | Largest ratio |
| --- | --- | ---: | ---: | ---: |
| Byte-range fold | Canonical key | 508/512 | 0.06765 | 1.21455 |
| Byte-range fold | Loose lookup | 511/512 | 0.71413 | 1.12500 |
| Byte-range fold | Strict lookup | 512/512 | 0.72429 | 1.00000 |
| Nibble-table fold | Canonical key | 508/512 | 0.06756 | 1.15683 |
| Nibble-table fold | Loose lookup | 512/512 | 0.75063 | 1.00000 |
| Nibble-table fold | Strict lookup | 512/512 | 0.75157 | 1.00000 |

[Counter samples, output comparisons, tests and measurement scripts](unicode-folded-keys.tar.xz)

## Guarded numeric escapes with physical line splices

Two readers compact hexadecimal digits across backslash-newline pairs and preserve the physical end of a fixed-width Unicode escape. The existing logical character reader handles trigraphs, horizontal padding and splices that span packets. On the cloud host, both implementations matched the submitted reader’s boolean result, end position and code point for 640,000 protected cases at each of three seeds. Three deliberate errors changed the end position, newline pairing or surrogate classification, and the independent comparison detected each one.

The complete direct-digit build matched 2,742 debug objects and both compiler streams for Lua, SQLite and musl at two tiers. Three refinement seeds, four 200,000-input lexer runs and 1,536 Clang-backed macro expansions per configuration in sixteen configurations passed. This entry covers correctness. The exact-source interner sweep records speed separately.

[Counter samples, output comparisons, tests and measurement scripts](translated-numeric-escape-oracles.tar.xz)

## Native lexer and Clang checks on the submitted identifier keys

At `23f8f0b32`, all three native refinement seeds passed 37 fixtures at 64 offsets, 50,570 equivalence spellings, 20,000 randomized inputs and 9,600 protected ends per seed. Four native lexer runs each compared 200,000 randomized inputs with and without digit separators. In C17 and C23, with trigraphs enabled or disabled, Clang and the submitted preprocessor agreed on all 1,536 expanded values in every tested window configuration.

[Counter samples, output comparisons, tests and measurement scripts](submitted-native-lexer-and-clang.tar.xz)

## Reusing the translated backslash position for identifier escapes

The key builder has already translated each leading backslash and knows its complete physical width. Passing that end to the UCN reader avoids translating it twice. Each of two candidates matched 1,920,000 protected reader outcomes. The complete interner matched its parent for 480,000 comparisons across the two candidates, including malformed spellings and trigraphs. The simpler compiler passed three refinement seeds, four lexer modes and all 2,742 debug objects and streams. Three deliberately wrong reader positions or loose-name choices were caught.

Clang verified 1,536 identifier alias expansions and a separate 1,184-spelling set that places splices before, within and after fixed-width escapes. Each set passed sixteen compiler configurations. These are cloud correctness results. The locked native interner measures the complete lookup and insertion performance independently.

[Counter samples, output comparisons, tests and measurement scripts](reuse-translated-backslash.tar.xz)

## Contiguous hexadecimal digits in full identifier lookup and insertion

Both fixed-digit readers matched the original success status, decoded code point and physical end across three seeds of 640,000 protected universal-character-name inputs. Each full intern sweep checked 39,843 guarded names and collision cases before measuring 90 widths and six spellings. In this independent run neither candidate met the per-size requirement. The largest increases occurred on contiguous numeric escapes such as `\u00e9`. The results include the unchanged submitted reader measured alongside them.

| Implementation | Operation | Cases at parity | Median ratio | Largest ratio |
| --- | --- | ---: | ---: | ---: |
| Submitted | Lookup | 539/540 | 0.66873 | 1.00151 |
| Submitted | Insertion | 538/540 | 0.65796 | 1.01961 |
| Packed hex digits | Lookup | 523/540 | 0.69406 | 1.25054 |
| Packed hex digits | Insertion | 525/540 | 0.66201 | 1.24496 |
| Direct hex digits | Lookup | 525/540 | 0.68982 | 1.22068 |
| Direct hex digits | Insertion | 526/540 | 0.65998 | 1.21020 |

[Counter samples, output comparisons, tests and measurement scripts](numeric-digit-reader-sizes.tar.xz)

## Six complete native compilations on the submitted identifier reader

The exact parent `c1d531dc1` and identifier revision `23f8f0b32` produced identical debug objects and compiler streams on both tiers for Lua, SQLite and musl. Each timing cell gives the median paired change over five rounds, with three processes per build and round. The old reader and the submitted reader used similar cycle counts on SQLite. The largest measured increase was Tier 0 musl at 0.988%. The changes to the translated backslash reader are evaluated separately from this revision.

| Configuration | Project | User cycles | Retired instructions |
| --- | --- | ---: | ---: |
| tier0 | lua | -0.033% | +0.068% |
| tier0 | sqlite | -0.240% | +0.015% |
| tier0 | musl | +0.988% | +0.033% |
| tier1 | lua | +0.242% | +0.017% |
| tier1 | sqlite | -0.013% | +0.002% |
| tier1 | musl | +0.211% | +0.020% |

[Counter samples, output comparisons, tests and measurement scripts](exact-identifier-complete-compilers.tar.xz)

## Native identifier timing after reusing a translated backslash

The complete three-seed sweep compared four interner implementations. Each case used independently checked spellings and forced hash collisions. Both candidates preserved all 1,920,000 guarded Unicode reader results. Reusing the already-translated backslash with the original digit reader (`afterchar`) cut cycles for the longest spliced numeric escapes by 10.30% on lookup and 11.49% on insertion. A five-byte identifier with a direct splice still took 1.96% more cycles on insertion. Combining the digit read as well (`afterpacket`) lost on both operations in that five-byte case. The submitted revision passed all sizes in this repeat. Its preceding exact-source sweep recorded a loss at 65,536 bytes, so both results are retained. The table gives the median of three paired ratios to the original.

| Reader | Operation | At parity | Median of all cases | 65,536-byte spliced numeric escape | Five-byte direct splice |
| --- | --- | ---: | ---: | ---: | ---: |
| submitted | Lookup | 540/540 | 0.67740 | 0.98221 | 0.98393 |
| submitted | Insertion | 540/540 | 0.64270 | 0.97144 | 1.00000 |
| afterchar | Lookup | 540/540 | 0.66329 | 0.89696 | 0.99889 |
| afterchar | Insertion | 539/540 | 0.62308 | 0.88513 | 1.01961 |
| afterpacket | Lookup | 539/540 | 0.61047 | 0.95366 | 1.00850 |
| afterpacket | Insertion | 539/540 | 0.57465 | 0.94553 | 1.03922 |

[Counter samples, output comparisons, tests and measurement scripts](translated-backslash-native-widths.tar.xz)

## Compacting short identifier splices before hashing

Commit `cc477e1bc` compacts complete direct LF, CR, CRLF and LFCR splices in an identifier of up to 64 physical bytes, then hashes the resulting spelling. In the same native run, the preceding source missed insertion at five bytes and the single-splice alternative missed insertion at one byte. The packet implementation reached parity in all 1,080 native comparisons across three seeds. Each ratio is the median of the candidate and original cycles paired by seed.

| Reader | Operation | At parity | Median ratio | Largest ratio | 65,536-byte spliced numeric escape |
| --- | --- | ---: | ---: | ---: | ---: |
| submitted | Lookup | 540/540 | 0.67720 | 0.99207 | 0.98762 |
| submitted | Insertion | 539/540 | 0.64187 | 1.01923 | 0.99392 |
| singleslice | Lookup | 540/540 | 0.64544 | 0.90674 | 0.90674 |
| singleslice | Insertion | 539/540 | 0.61818 | 1.03704 | 0.90722 |
| packetsplice | Lookup | 540/540 | 0.62605 | 0.92577 | 0.90800 |
| packetsplice | Insertion | 540/540 | 0.59599 | 1.00000 | 0.90695 |

The independent comparisons matched 480,000 bounded identifier keys and 1,920,000 guarded Unicode reader cases. The integrated Release build passed the 39 permanent fixtures at every alignment, 50,570 generated spellings, four lexer modes at 200,000 fuzz inputs each and Clang comparisons for 1,184 numeric and 1,536 mixed macro expansions. The tests detected all three mutations of newline removal and hashing. Lua, SQLite and musl produced 2,742 byte-identical debug objects and matching compiler output and diagnostics against main across both tiers. Paired process timings on the 9700X run separately.

[Counter samples, output comparisons, tests and measurement scripts](short-splice-packet-native.tar.xz)

## Native identifier tests and debug objects in matching build directories

On `cc477e1bc`, the 9700X reproduced all 2,742 debug objects and both output streams across two compiler tiers. This replay compiled the parent and revision in the same directory for each workload. The original native Lua check compared hashes obtained in different directories. DWARF embedded those two paths in `DW_AT_comp_dir`. Recompiling the same file in the historical directory reproduced the archived parent hash, and the full replay reproduced the original revision hashes. All three refinement seeds, the four lexer modes, 1,536 mixed and 1,184 numeric macro spellings in each dialect and trigraph setting, and the baked tables passed. All 22 hosted checks that ran on the submitted commit passed.

[Counter samples, output comparisons, tests and measurement scripts](native-identifier-matched-working-directories.tar.xz)

## Complete compilation cycles with the short-splice identifier reader

For revision `cc477e1bc`, five paired rounds timed three fresh compiler processes per label and workload. The main compiler served as the designated baseline and again as the unchanged control. All runs succeeded. Every row uses the median of five within-round ratios. The absolute user-cycle gate still has misses in the six normal compilations. The previous same-directory comparison established identical debug objects and streams for this revision.

| Project | Compiler mode | Head vs main cycles | Unchanged control vs main | Head vs control cycles | Head vs main instructions |
| --- | --- | ---: | ---: | ---: | ---: |
| Lua | Tier 0 | -0.410% | -0.030% | -0.381% | +0.065% |
| Lua | Tier 1 | +0.006% | +0.034% | -0.064% | +0.016% |
| SQLite | Tier 0 | -0.140% | -0.113% | -0.219% | +0.015% |
| SQLite | Tier 1 | -0.175% | +0.009% | -0.184% | +0.002% |
| musl | Tier 0 | +0.440% | +0.755% | -0.714% | +0.033% |
| musl | Tier 1 | +0.240% | +0.279% | -0.151% | +0.024% |

[Counter samples, output comparisons, tests and measurement scripts](submitted-short-splice-whole-compilations.tar.xz)

## Shared interner lookups during preprocessing and code generation

An instrumented Release build and the submitted compiler on the cloud host produced identical streams for every workload and identical objects for every complete compilation. The dedicated long or escaped refiner was reached 284 times on a trigraph fixture and zero times on the ordinary workloads. The shared lookup still confirmed 26,404 suffixes in each complete musl compilation. All of those spellings were 32 bytes or shorter. A local lookup replay used synthetic spellings with these observed hit, miss and length counts. Reusing a 64-byte source packet or comparing rounded suffix words gave mixed results across projects.

| Project | Driver mode | Generic lookups | Suffix checks | Suffix checks at 17–32 bytes | Suffix checks at 33–64 bytes | Long or escaped refiner |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| lua | Preprocessing | 18,180 | 5,208 | 4,196 | 444 | 0 |
| lua | Tier 0 | 16,805 | 3,389 | 2,502 | 222 | 0 |
| lua | Tier 1 | 16,805 | 3,389 | 2,502 | 222 | 0 |
| sqlite | Preprocessing | 6,589 | 1,330 | 1,074 | 110 | 0 |
| sqlite | Tier 0 | 3,814 | 720 | 565 | 55 | 0 |
| sqlite | Tier 1 | 3,814 | 720 | 565 | 55 | 0 |
| musl | Preprocessing | 293,957 | 4,855 | 2,778 | 0 | 0 |
| musl | Tier 0 | 449,410 | 26,404 | 14,110 | 0 | 0 |
| musl | Tier 1 | 449,410 | 26,404 | 14,110 | 0 | 0 |

[Counter samples, output comparisons, tests and measurement scripts](ordinary-intern-lookup-reach.tar.xz)

## Identifier comparison after restoring the generic intern-table lookup

The identifier reader at `d1cf2b3bbc875e9ae01492d209c8dc84277a0a25` retains the generic intern-table lookup used by main. The native comparison combined the exact PR sources with main `e7f9c792e484fcf47113e4988b312b11b6b0a9e4` (tree `850f1ae18ff92341015dd99f87755dfff665277b`). Separate Release executables measured the original reader, current main and the scoped change on the locked 9700X. Three seeds each exercised 39,843 guarded names and forced hash collisions. The sweep covers six spellings at ninety widths through 65,536 bytes. Ratios are paired within each seed and a median is taken at each width.

| Baseline | Operation | Cases at or below baseline | Median ratio | Slowest ratio |
| --- | --- | ---: | ---: | ---: |
| original | Lookup | 540/540 | 0.63572 | 0.96271 |
| original | Insertion | 540/540 | 0.63250 | 1.00000 |
| main | Lookup | 540/540 | 0.65061 | 0.96453 |
| main | Insertion | 540/540 | 0.63095 | 1.00000 |

[Counter samples, output comparisons, tests and measurement scripts](scoped-lookup-widths.tar.xz)

## Identifier packets with the shared interner restored

Revision `d1cf2b3bbc875e9ae01492d209c8dc84277a0a25` was merged independently onto `e7f9c792e484fcf47113e4988b312b11b6b0a9e4`, producing measured tree `850f1ae18ff92341015dd99f87755dfff665277b`. It limits this change to the handling of identifier spellings. The generic intern-table comparator has the same source as main. All 2,742 ordinary objects and both compiler streams matched the baseline. Three refinement seeds, four 200,000-input lexer modes, baked tables and the Clang macro checks passed. Each of two additional C17 inputs exported 1,024 integer values. The three Buster compilers produced identical debug objects and streams, and all values matched Clang and their expected integers.

| Comparison | Operation | At or below baseline | Median ratio | Largest ratio |
| --- | --- | ---: | ---: | ---: |
| original | Lookup | 540/540 | 0.63572 | 0.96271 |
| original | Insertion | 540/540 | 0.63250 | 1.00000 |
| main | Lookup | 540/540 | 0.65061 | 0.96453 |
| main | Insertion | 540/540 | 0.63095 | 1.00000 |

Four independently locked rounds used fresh byte-verified copies of each compiler on one core. Each build occupied every launch position in each half. Each alias made four complete compilations per workload. The two generated inputs use 1,024 declarations followed by 1,024 uses. Long names use 128–896 repeated ASCII bytes. The escaped input pairs universal character names and spliced spellings with their UTF-8 and physical equivalents. Both use the default language implementation with C17 selected. Entries give geometric-mean changes in elapsed time / user cycles relative to the two fresh main copies. The cycle range covers the four scoped-reader rounds.

| Workload | Original timing executable | Submitted interner | Scoped reader | Scoped reader cycle range |
| --- | ---: | ---: | ---: | ---: |
| Tier 0 Lua | -0.329% / -0.081% | +1.946% / +0.244% | -0.065% / -0.042% | -0.234% to +0.233% |
| Tier 0 SQLite | -1.394% / +0.209% | -1.147% / -0.001% | -0.796% / +0.227% | +0.034% to +0.430% |
| Tier 0 musl | +0.206% / -0.018% | +0.723% / +0.021% | -0.530% / -0.333% | -0.789% to -0.090% |
| Tier 1 Lua | -0.423% / +0.175% | +0.246% / +0.580% | -0.459% / -0.153% | -0.260% to +0.016% |
| Tier 1 SQLite | +0.373% / +0.171% | +0.283% / +0.371% | -0.447% / -0.067% | -0.157% to +0.079% |
| Tier 1 musl | +0.142% / +0.271% | -0.253% / +0.017% | -1.096% / -0.180% | -0.606% to +0.087% |
| Long C17 identifiers | -4.987% / -0.457% | -15.366% / -19.833% | +11.252% / -18.644% | -20.672% to -17.317% |
| Escaped or line-spliced C17 identifiers | -24.551% / -2.663% | -13.915% / -2.939% | -12.125% / -2.864% | -3.417% to -2.512% |

### Combined ordinary compilations

| Change | Elapsed time | User cycles | Baseline alias, cycles | Candidate alias, cycles |
| --- | ---: | ---: | ---: | ---: |
| Original timing executable | +0.076% | +0.168% | +0.099% | +0.179% |
| Submitted interner | +0.136% | +0.210% | +0.099% | +0.148% |
| Scoped reader | -0.675% | -0.139% | +0.099% | +0.127% |


[Counter samples, output comparisons, tests and measurement scripts](scoped-reader-fresh-processes.tar.xz)

## Sixteen identifier translation units per compiler invocation

On one translation unit with long ASCII identifiers, the four fresh-copy comparisons gave elapsed changes of +4.438%, -7.915%, +49.712%, +6.396%. The geometric mean was +11.252% elapsed and -18.644% user cycles. Comparing the two copies of the same compiler across these trials gave +8.134% elapsed on main and +29.131% on the PR.

The follow-up used sixteen distinct file paths containing the same fixture per compiler invocation. Each input had 1,024 declarations and 1,024 uses. Both compilers produced the same 32 debug objects and compiler streams. The timing driver ran four compiles for each copy, for each fixture, in each of three independently locked rounds. The two fresh copies of each compiler rotated through all three positions in their respective halves. Entries compare the two copies of revision `d1cf2b3bb` to the two fresh main copies.

| Input | Elapsed change in each round | Combined elapsed | Combined user cycles |
| --- | --- | ---: | ---: |
| Long ASCII identifiers | -19.046%, -19.222%, -19.459% | -19.242% | -21.969% |
| Escaped and spliced identifiers | -0.243%, -0.989%, -2.066% | -1.102% | -1.334% |

[Counter samples, output comparisons, tests and measurement scripts](identifier-batch-compiles.tar.xz)

## Compiling identifier-heavy projects with the merge commit and its main parent

Buster merge-queue commit `c4491d9b6408aabfacd09c99e6d4ba9e143fa460` was compiled separately from its immediate main parent `6cef2ce60f1619edf52b1c5c8ff926573a05933e`. Source hashes were checked before each Release build. Each compiler processed the same sixteen C17 translation units per input. Both compilers produced identical debug objects for all 32 files and matching output and diagnostics.

Each of the three locked rounds used a single 9700X core. Four processes per executable copy compiled all sixteen units. Two fresh copies per compiler rotated through each launch position alongside the original unmodified main executable. The table gives changes relative to the two fresh main copies.

| Input | Elapsed changes by round | Combined elapsed | Combined user cycles |
| --- | --- | ---: | ---: |
| Long ASCII identifiers | -20.835%, -20.307%, -18.308% | -19.824% | -22.381% |
| Escaped and spliced identifiers | +1.730%, -3.615%, -0.860% | -0.939% | -1.076% |

[Counter samples, output comparisons, tests and measurement scripts](queued-identifier-compilers.tar.xz)
