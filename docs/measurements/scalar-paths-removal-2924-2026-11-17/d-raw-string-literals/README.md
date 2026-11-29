# Raw string literal decoding (#3446)

## Raw byte strings in the full checker and on guarded inputs

The checker’s old raw narrow and u8 readers decode each character separately. The candidate validates UTF-8 and raw-string terminators in bounded packets, then copies the valid prefix. It preserves the length and the committed output when a character is invalid or a 64-bit output length overflows. Each of three guarded sweeps compared 173,520 cases. An independent enumeration checked 2,236,416 byte-pair and boundary cases.

The complete Release compiler passed 838,341 checker checks and 107 Clang corpus symbol comparisons. The 96-symbol fixture agrees with GCC in all 18,864 data bytes, including empty, UTF-8, wide and ordinary strings. Another 216 compilations checked adjacent raw and extended ordinary literals, including invalid escapes. All 1,371 production objects and diagnostic streams matched main. Instrumentation found no raw narrow or u8 literals in those project files.

The 9700X size matrix covers 220 lengths from zero to 2,049 bytes, seven input shapes, two encodings and both measure and write passes. Each comparison uses the median of three seed ratios against the historical character reader. Random malformed inputs missed most sizes.

| Input shape | Ordinary buffer at parity | Median cycle ratio | Protected edge at parity | Median cycle ratio |
| --- | ---: | ---: | ---: | ---: |
| ASCII | 873/880 | 0.0751 | 695/880 | 0.6062 |
| UTF-8 sequence | 873/880 | 0.1023 | 699/880 | 0.5796 |
| Closing parentheses | 873/880 | 0.0479 | 864/880 | 0.0297 |
| Backslashes | 873/880 | 0.0754 | 690/880 | 0.6021 |
| Random bytes | 3/880 | 1.1759 | 66/880 | 1.0370 |
| Isolated continuation | 852/880 | 0.1578 | 660/880 | 0.6396 |
| Embedded closing sequence | 814/880 | 0.2255 | 545/880 | 0.8980 |


[Counter samples, output comparisons, tests and measurement scripts](raw-byte-validity-and-widths.tar.xz)
