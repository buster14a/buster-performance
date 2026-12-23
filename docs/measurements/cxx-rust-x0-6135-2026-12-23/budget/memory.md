## Live bytes at the end of a unit, KiB (template tape)

| Table | `containers` | `regex` | `ranges` | `llvm` | `json` |
| --- | ---: | ---: | ---: | ---: | ---: |
| Text tape | 1,815 | 1,729 | 1,946 | 2,918 | 2,806 |
| Names | 133 | 124 | 125 | 270 | 177 |
| Declarations | 1,196 | 1,070 | 1,170 | 1,908 | 1,672 |
| Scopes and their search orders | 939 | 835 | 988 | 1,148 | 1,157 |
| Name lookup | 1,081 | 932 | 1,052 | 1,546 | 1,298 |
| Types | 437 | 600 | 479 | 1,344 | 851 |
| Type lookup | 1,452 | 1,692 | 1,593 | 2,000 | 1,849 |
| Typed and template tapes | 758 | 918 | 984 | 1,464 | 1,489 |
| Bodies, classes, specializations | 271 | 254 | 276 | 529 | 371 |
| **All** | **8,081** | **8,154** | **8,614** | **13,128** | **11,671** |
| Name lookup: rows in a line of five | 1.1 | 1.1 | 1.1 | 1.3 | 1.2 |

## What fresh memory costs, K cycles a MiB

| Area | 4 KiB pages on demand: kernel | Writing it | At once: kernel | Writing it | 2 MiB pages: kernel | Writing it | Giving 4 KiB pages back | 2 MiB |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 2 MiB | 319 | 270 | 252 | 39 | 44 | 36 | 65 | 8 |
| 4 MiB | 320 | 253 | 415 | 217 | 88 | 127 | 62 | 6 |
| 8 MiB | 322 | 245 | 428 | 218 | 111 | 171 | 61 | 5 |
| 16 MiB | 337 | 250 | 435 | 218 | 122 | 193 | 61 | 5 |
| 32 MiB | 442 | 251 | 449 | 217 | 128 | 204 | 65 | 4 |

## How far back the reader's visits to the tapes go (template tape)

| Unit | Pass | Visits to 64-entry blocks | Within 48 KiB (L1D) | To 1 MiB (L2) | Beyond L2 | Median distance, KiB |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| `containers` | declarations | 7,715 | 31% | 0% | 68% | 1,714 |
| `containers` | definitions | 10,323 | 62% | 0% | 38% | 0 |
| `containers` | plain bodies | 1,536 | 72% | 1% | 27% | 0 |
| `containers` | class instances | 538 | 88% | 0% | 12% | 0 |
| `containers` | function instances | 811 | 71% | 7% | 22% | 7 |
| `llvm` | declarations | 12,115 | 27% | 0% | 73% | 2,820 |
| `llvm` | definitions | 13,102 | 66% | 0% | 34% | 0 |
| `llvm` | plain bodies | 11,182 | 73% | 1% | 26% | 0 |
| `llvm` | class instances | 2,410 | 95% | 0% | 5% | 1 |
| `llvm` | function instances | 2,981 | 81% | 8% | 12% | 3 |

## Bytes moved for each instance that the object needs

| Unit | Classes and functions made | Needed by the object | Reading again, bytes for each needed one | Template tape |
| --- | ---: | ---: | ---: | ---: |
| `containers` | 2,383 | 49% | 673 | 210 |
| `regex` | 5,252 | 76% | 313 | 129 |
| `ranges` | 3,580 | 40% | 721 | 403 |
| `llvm` | 10,728 | 7% | 3,720 | 1,017 |
| `json` | 7,177 | 77% | 335 | 149 |
