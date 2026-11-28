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
