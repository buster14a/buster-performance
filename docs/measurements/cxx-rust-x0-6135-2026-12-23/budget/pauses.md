11 rounds at each of 8 placements. The counters ran 100.00% of the time.

## What a pause costs

| Interrupted, and by what | Unit | Pauses | Cycles a pause | Placements | Instructions | Mispredicts | Op-cache misses | L1I misses | Of the work |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Reading a body, by reading a class | `containers` | 1,527 | **512** | 468 to 577 | -7 | 8.5 | 256 | 204 | +5.6% |
| Reading a body, by reading a class | `regex` | 2,860 | **487** | 461 to 536 | 100 | 7.7 | 203 | 151 | +9.3% |
| Reading a body, by reading a class | `ranges` | 2,426 | **504** | 462 to 564 | 124 | 7.4 | 207 | 149 | +9.3% |
| Reading a body, by reading a class | `llvm` | 7,077 | **513** | 483 to 556 | 83 | 7.9 | 197 | 145 | +10.6% |
| Reading a body, by reading a class | `json` | 5,042 | **437** | 408 to 459 | 98 | 7.1 | 177 | 122 | +9.3% |
| Reading a body, by reading another body | `containers` | 856 | **249** | 237 to 256 | 97 | 4.3 | 47 | 23 | +8.8% |
| Reading a body, by reading another body | `regex` | 2,392 | **203** | 190 to 215 | 100 | 3.6 | 35 | 17 | +11.4% |
| Reading a body, by reading another body | `ranges` | 1,154 | **287** | 272 to 297 | 103 | 5.1 | 49 | 25 | +7.5% |
| Reading a body, by reading another body | `llvm` | 3,651 | **360** | 349 to 367 | 97 | 6.2 | 61 | 25 | +12.9% |
| Reading a body, by reading another body | `json` | 2,135 | **196** | 187 to 200 | 97 | 3.2 | 32 | 14 | +6.8% |
| Reading a body, by copying a class | `containers` | 1,527 | **271** | 250 to 307 | 94 | 4.7 | 78 | 27 | +4.3% |
| Reading a body, by copying a class | `regex` | 2,860 | **212** | 200 to 228 | 94 | 4.1 | 54 | 20 | +5.9% |
| Reading a body, by copying a class | `ranges` | 2,426 | **227** | 201 to 261 | 94 | 4.0 | 65 | 22 | +5.1% |
| Reading a body, by copying a class | `llvm` | 7,077 | **255** | 243 to 261 | 94 | 4.7 | 45 | 19 | +9.9% |
| Reading a body, by copying a class | `json` | 5,042 | **211** | 194 to 228 | 94 | 4.1 | 47 | 20 | +6.6% |
| Reading a body, by copying a body | `containers` | 856 | **132** | 125 to 148 | 94 | 1.8 | 14 | 9 | +12.4% |
| Reading a body, by copying a body | `regex` | 2,392 | **75** | 68 to 79 | 94 | 0.5 | 7 | 4 | +18.6% |
| Reading a body, by copying a body | `ranges` | 1,154 | **121** | 111 to 130 | 94 | 1.8 | 12 | 8 | +14.6% |
| Reading a body, by copying a body | `llvm` | 3,651 | **173** | 170 to 182 | 94 | 2.6 | 20 | 10 | +10.5% |
| Reading a body, by copying a body | `json` | 2,135 | **78** | 70 to 84 | 94 | 0.5 | 6 | 5 | +10.6% |
| Copying a class, by copying another | `containers` | 371 | **22** | -20 to 41 | 112 | 3.2 | 1 | 3 | +0.9% |
| Copying a class, by copying another | `regex` | 617 | **17** | -6 to 30 | 76 | 2.0 | -1 | 2 | +1.0% |
| Copying a class, by copying another | `ranges` | 655 | **21** | -2 to 33 | 53 | 1.7 | -1 | 2 | +1.7% |
| Copying a class, by copying another | `llvm` | 1,852 | **67** | 41 to 78 | 51 | 2.7 | -1 | 5 | +3.8% |
| Copying a class, by copying another | `json` | 945 | **21** | 6 to 55 | 65 | 2.1 | -3 | 3 | +1.2% |

## Four instances a pause

| Unit | One a pause: added, K cycles | Four a pause: added | Of one a pause |
| --- | ---: | ---: | ---: |
| `containers` | 417 | 234 | 0.56 |
| `regex` | 609 | 331 | 0.54 |
| `ranges` | 529 | 308 | 0.58 |
| `llvm` | 1788 | 1150 | 0.64 |
| `json` | 1058 | 580 | 0.55 |

## The reader compiled for less code

| Unit | Nested in bodies | `-O3`, M cycles nested | `-O2` against it | `-Os` against it | Added by nesting: `-O3` | `-O2` | `-Os` |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `containers` | classes | 14.97 | 1.006 | 1.061 | 5.6% | 5.7% | 5.1% |
| `containers` | functions | 2.63 | 1.008 | 1.066 | 8.8% | 9.0% | 7.7% |
| `regex` | classes | 16.60 | 1.005 | 1.048 | 9.3% | 8.8% | 8.0% |
| `regex` | functions | 4.74 | 1.009 | 1.069 | 11.4% | 11.1% | 10.0% |
| `ranges` | classes | 14.52 | 1.003 | 1.058 | 9.3% | 8.7% | 7.6% |
| `ranges` | functions | 4.75 | 1.007 | 1.076 | 7.5% | 7.6% | 6.8% |
| `llvm` | classes | 38.21 | 1.004 | 1.039 | 10.6% | 9.7% | 9.2% |
| `llvm` | functions | 11.44 | 1.012 | 1.074 | 12.9% | 13.3% | 11.6% |
| `json` | classes | 25.78 | 1.003 | 1.052 | 9.3% | 8.8% | 7.7% |
| `json` | functions | 6.51 | 1.007 | 1.073 | 6.8% | 6.6% | 6.1% |
