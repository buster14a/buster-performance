9 rounds at each of 8 placements. The counters ran 100.00% of the time.

## What a pause costs

| Interrupted, and by what | Unit | Pauses | Cycles a pause | Placements | Instructions | Mispredicts | Op-cache misses | L1I misses | Of the work |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Reading a body, by reading a class | `containers` | 1,527 | **630** | 573 to 656 | 30 | 9.4 | 286 | 247 | +6.5% |
| Reading a body, by reading a class | `regex` | 2,860 | **522** | 502 to 565 | 124 | 8.0 | 210 | 173 | +9.6% |
| Reading a body, by reading a class | `ranges` | 2,426 | **530** | 510 to 555 | 142 | 7.9 | 216 | 179 | +9.4% |
| Reading a body, by reading a class | `llvm` | 7,077 | **555** | 512 to 607 | 108 | 8.6 | 213 | 168 | +11.2% |
| Reading a body, by reading a class | `json` | 5,042 | **477** | 422 to 502 | 118 | 7.5 | 176 | 143 | +9.9% |
| Reading a body, by reading another body | `containers` | 856 | **272** | 243 to 280 | 97 | 4.7 | 44 | 21 | +9.2% |
| Reading a body, by reading another body | `regex` | 2,392 | **207** | 196 to 218 | 100 | 3.4 | 29 | 15 | +11.2% |
| Reading a body, by reading another body | `ranges` | 1,154 | **312** | 303 to 329 | 103 | 5.6 | 49 | 24 | +7.9% |
| Reading a body, by reading another body | `llvm` | 3,651 | **388** | 382 to 406 | 97 | 6.7 | 64 | 30 | +13.5% |
| Reading a body, by reading another body | `json` | 2,135 | **183** | 173 to 192 | 97 | 2.9 | 28 | 13 | +6.1% |
| Reading a body, by copying a class | `containers` | 1,527 | **275** | 247 to 324 | 94 | 4.5 | 89 | 34 | +4.1% |
| Reading a body, by copying a class | `regex` | 2,860 | **215** | 197 to 232 | 94 | 3.9 | 65 | 25 | +5.8% |
| Reading a body, by copying a class | `ranges` | 2,426 | **233** | 213 to 244 | 94 | 4.0 | 77 | 27 | +5.1% |
| Reading a body, by copying a class | `llvm` | 7,077 | **270** | 256 to 274 | 94 | 4.7 | 55 | 21 | +10.3% |
| Reading a body, by copying a class | `json` | 5,042 | **217** | 190 to 243 | 94 | 4.1 | 54 | 20 | +6.6% |
| Reading a body, by copying a body | `containers` | 856 | **172** | 166 to 182 | 94 | 2.7 | 30 | 11 | +13.2% |
| Reading a body, by copying a body | `regex` | 2,392 | **119** | 113 to 125 | 94 | 1.7 | 17 | 8 | +21.5% |
| Reading a body, by copying a body | `ranges` | 1,154 | **174** | 168 to 181 | 94 | 3.1 | 32 | 9 | +16.5% |
| Reading a body, by copying a body | `llvm` | 3,651 | **216** | 195 to 231 | 94 | 3.8 | 41 | 15 | +11.8% |
| Reading a body, by copying a body | `json` | 2,135 | **123** | 114 to 142 | 94 | 1.5 | 17 | 7 | +12.9% |
| Copying a class, by copying another | `containers` | 371 | **32** | -2 to 82 | 98 | 3.2 | -5 | 7 | +1.1% |
| Copying a class, by copying another | `regex` | 617 | **34** | -1 to 54 | 68 | 1.9 | 1 | 3 | +1.6% |
| Copying a class, by copying another | `ranges` | 655 | **47** | 35 to 84 | 55 | 1.8 | -1 | 1 | +4.8% |
| Copying a class, by copying another | `llvm` | 1,852 | **95** | 65 to 111 | 49 | 2.5 | 1 | 2 | +5.7% |
| Copying a class, by copying another | `json` | 945 | **42** | 17 to 72 | 56 | 1.9 | -1 | 2 | +2.6% |

## Four instances a pause

| Unit | One a pause: added, K cycles | Four a pause: added | Of one a pause |
| --- | ---: | ---: | ---: |
| `containers` | 420 | 244 | 0.58 |
| `regex` | 615 | 355 | 0.58 |
| `ranges` | 553 | 294 | 0.53 |
| `llvm` | 1904 | 1241 | 0.65 |
| `json` | 1099 | 578 | 0.53 |

## The reader compiled for less code

| Unit | Nested in bodies | `-O3`, M cycles nested | `-O2` against it | `-Os` against it | Added by nesting: `-O3` | `-O2` | `-Os` |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `containers` | classes | 15.44 | 1.000 | 1.049 | 6.5% | 6.8% | 5.4% |
| `containers` | functions | 2.73 | 0.999 | 1.052 | 9.2% | 9.2% | 8.0% |
| `regex` | classes | 17.09 | 0.999 | 1.039 | 9.6% | 9.7% | 8.0% |
| `regex` | functions | 4.90 | 1.002 | 1.056 | 11.2% | 11.7% | 9.8% |
| `ranges` | classes | 15.05 | 0.996 | 1.046 | 9.4% | 9.6% | 8.0% |
| `ranges` | functions | 4.94 | 0.999 | 1.059 | 7.9% | 8.1% | 6.9% |
| `llvm` | classes | 39.47 | 1.000 | 1.030 | 11.2% | 10.9% | 10.0% |
| `llvm` | functions | 11.98 | 1.001 | 1.053 | 13.5% | 13.8% | 11.7% |
| `json` | classes | 26.70 | 0.997 | 1.040 | 9.9% | 9.8% | 8.1% |
| `json` | functions | 6.77 | 0.999 | 1.058 | 6.1% | 6.7% | 5.7% |
