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
