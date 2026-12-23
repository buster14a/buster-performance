7 runs at each of 8 placements. The counters ran 100.00% of the time.

## Rates of reading

| Unit | Pass | Tokens | Cycles a token | Placements | Instructions | Mispredicts | Op-cache misses | L1I misses | From L2 | From L3 | Memory |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `containers` | declarations | 220,151 | **66.0** | 65.0 to 68.2 | 155 | 0.48 | 6.09 | 4.19 | 200 | 226 | 25 |
| `containers` | definitions | 135,937 | **59.1** | 58.5 to 59.6 | 184 | 0.57 | 5.40 | 3.73 | 152 | 113 | 7 |
| `containers` | plain | 12,438 | **66.5** | 66.0 to 66.9 | 199 | 0.62 | 5.55 | 3.50 | 253 | 209 | 11 |
| `containers` | class-instances | 106,430 | **53.3** | 52.6 to 56.6 | 164 | 0.35 | 4.63 | 3.19 | 300 | 131 | 9 |
| `containers` | function-instances | 26,814 | **61.6** | 60.9 to 62.3 | 186 | 0.54 | 6.55 | 4.23 | 323 | 200 | 8 |
| `regex` | declarations | 196,919 | **66.6** | 65.7 to 69.1 | 156 | 0.51 | 6.27 | 4.32 | 201 | 221 | 22 |
| `regex` | definitions | 142,158 | **59.5** | 58.9 to 60.3 | 179 | 0.60 | 5.37 | 3.73 | 150 | 111 | 7 |
| `regex` | plain | 12,015 | **65.5** | 65.2 to 66.1 | 200 | 0.60 | 5.31 | 3.37 | 242 | 197 | 10 |
| `regex` | class-instances | 130,298 | **49.0** | 48.2 to 51.9 | 155 | 0.29 | 4.36 | 2.96 | 412 | 95 | 8 |
| `regex` | function-instances | 67,084 | **53.2** | 52.6 to 53.7 | 182 | 0.38 | 5.62 | 3.41 | 417 | 115 | 5 |
| `ranges` | declarations | 230,247 | **66.2** | 65.2 to 69.0 | 155 | 0.48 | 6.31 | 4.29 | 204 | 225 | 26 |
| `ranges` | definitions | 149,420 | **60.1** | 59.5 to 60.6 | 184 | 0.57 | 5.50 | 3.74 | 167 | 126 | 8 |
| `ranges` | plain | 13,793 | **60.1** | 59.6 to 60.6 | 192 | 0.52 | 4.65 | 3.07 | 227 | 173 | 9 |
| `ranges` | class-instances | 77,785 | **50.2** | 49.7 to 52.6 | 151 | 0.33 | 4.57 | 3.17 | 393 | 116 | 10 |
| `ranges` | function-instances | 69,799 | **53.3** | 52.6 to 53.8 | 184 | 0.40 | 5.30 | 3.40 | 293 | 94 | 4 |
| `llvm` | declarations | 338,645 | **71.2** | 69.8 to 74.5 | 153 | 0.48 | 5.78 | 4.13 | 212 | 197 | 39 |
| `llvm` | definitions | 150,520 | **61.1** | 60.4 to 61.7 | 177 | 0.61 | 5.53 | 3.76 | 150 | 119 | 11 |
| `llvm` | plain | 100,075 | **58.1** | 57.8 to 58.5 | 192 | 0.45 | 4.51 | 3.07 | 198 | 141 | 9 |
| `llvm` | class-instances | 401,164 | **51.4** | 50.7 to 54.5 | 162 | 0.29 | 4.52 | 3.05 | 414 | 90 | 9 |
| `llvm` | function-instances | 88,707 | **52.3** | 52.0 to 52.7 | 180 | 0.35 | 4.85 | 3.13 | 356 | 101 | 4 |
| `json` | declarations | 301,803 | **68.0** | 66.3 to 69.9 | 156 | 0.43 | 5.54 | 3.86 | 177 | 197 | 33 |
| `json` | definitions | 244,479 | **53.9** | 53.3 to 54.5 | 176 | 0.47 | 4.55 | 3.21 | 116 | 87 | 7 |
| `json` | plain | 21,775 | **61.4** | 61.1 to 62.0 | 187 | 0.53 | 4.70 | 3.10 | 207 | 219 | 18 |
| `json` | class-instances | 189,821 | **50.8** | 50.3 to 53.2 | 157 | 0.29 | 4.43 | 2.94 | 399 | 105 | 12 |
| `json` | function-instances | 98,460 | **50.5** | 50.0 to 51.1 | 177 | 0.38 | 4.53 | 2.97 | 251 | 90 | 4 |

The last three are fills for 1,000 tokens.

## The ceiling: what instantiating by reading again costs

| Unit | When | Classes | Their members, M cycles | Functions | Their bodies, M cycles | Together | Settled calls | At 1,000 cycles each | Plan's budget | Share | With the charge |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `containers` | cold | 1,527 | 5.67 | 856 | 1.65 | 7.32 | 312 | 0.31 | 46.3 | 15.8% | 16.4% |
| `containers` | after an image | 614 | 4.22 | 414 | 1.17 | 5.39 | 69 | 0.07 | 7.2 | 74.8% | 75.1% |
| `regex` | cold | 2,860 | 6.38 | 2,392 | 3.57 | 9.95 | 672 | 0.67 |  |  |  |
| `regex` | after an image | 1,867 | 5.84 | 1,816 | 3.38 | 9.22 | 431 | 0.43 |  |  |  |
| `ranges` | cold | 2,426 | 3.91 | 1,154 | 3.72 | 7.62 | 1,052 | 1.05 |  |  |  |
| `ranges` | after an image | 736 | 1.98 | 188 | 0.67 | 2.64 | 52 | 0.05 |  |  |  |
| `llvm` | cold | 7,077 | 20.62 | 3,651 | 4.64 | 25.26 | 1,005 | 1.00 | 87.3 | 28.9% | 29.7% |
| `llvm` | after an image | 82 | 0.86 | 50 | 0.23 | 1.09 | 26 | 0.03 | 3.0 | 36.4% | 37.0% |
| `json` | cold | 5,042 | 9.65 | 2,135 | 4.97 | 14.62 | 1,163 | 1.16 |  |  |  |
| `json` | after an image | 687 | 1.65 | 296 | 1.52 | 3.18 | 469 | 0.47 |  |  |  |

## The three methods, M cycles

| Unit | When | Method | Definitions | Classes | Functions | All three | Against reading again | Worst placement | Share of the budget saved |
| --- | --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `containers` | cold | read again | 8.04 | 5.67 | 1.65 | 15.36 | 1.00 | 1.00 |  |
| `containers` | cold | side table | 11.41 | 6.07 | 1.61 | 19.09 | 1.24 | 1.28 | -8.1% |
| `containers` | cold | template tape | 8.29 | 0.94 | 0.28 | 9.50 | 0.62 | 0.68 | 12.6% |
| `containers` | after an image | read again | 0.00 | 4.22 | 1.17 | 5.39 | 1.00 | 1.00 |  |
| `containers` | after an image | side table | 0.00 | 4.44 | 1.25 | 5.69 | 1.06 | 1.07 | -4.2% |
| `containers` | after an image | template tape | 0.00 | 0.87 | 0.20 | 1.07 | 0.20 | 0.20 | 60.0% |
| `regex` | cold | read again | 8.46 | 6.38 | 3.57 | 18.41 | 1.00 | 1.00 |  |
| `regex` | cold | side table | 11.72 | 6.88 | 3.41 | 22.01 | 1.20 | 1.23 |  |
| `regex` | cold | template tape | 8.68 | 1.01 | 0.52 | 10.20 | 0.55 | 0.61 |  |
| `regex` | after an image | read again | 0.00 | 5.84 | 3.38 | 9.22 | 1.00 | 1.00 |  |
| `regex` | after an image | side table | 0.00 | 6.24 | 3.32 | 9.57 | 1.04 | 1.05 |  |
| `regex` | after an image | template tape | 0.00 | 1.17 | 0.50 | 1.67 | 0.18 | 0.18 |  |
| `ranges` | cold | read again | 8.98 | 3.91 | 3.72 | 16.61 | 1.00 | 1.00 |  |
| `ranges` | cold | side table | 12.84 | 4.23 | 3.10 | 20.18 | 1.22 | 1.27 |  |
| `ranges` | cold | template tape | 9.19 | 0.66 | 0.39 | 10.24 | 0.62 | 0.68 |  |
| `ranges` | after an image | read again | 0.00 | 1.98 | 0.67 | 2.64 | 1.00 | 1.00 |  |
| `ranges` | after an image | side table | 0.00 | 2.11 | 0.70 | 2.81 | 1.06 | 1.08 |  |
| `ranges` | after an image | template tape | 0.00 | 0.42 | 0.09 | 0.52 | 0.20 | 0.20 |  |
| `llvm` | cold | read again | 9.20 | 20.62 | 4.64 | 34.46 | 1.00 | 1.00 |  |
| `llvm` | cold | side table | 13.31 | 22.46 | 4.81 | 40.58 | 1.18 | 1.21 | -7.0% |
| `llvm` | cold | template tape | 9.75 | 2.95 | 0.74 | 13.44 | 0.39 | 0.42 | 24.1% |
| `llvm` | after an image | read again | 0.00 | 0.86 | 0.23 | 1.09 | 1.00 | 1.00 |  |
| `llvm` | after an image | side table | 0.00 | 0.91 | 0.22 | 1.13 | 1.03 | 1.05 | -1.3% |
| `llvm` | after an image | template tape | 0.00 | 0.15 | 0.04 | 0.18 | 0.17 | 0.17 | 30.3% |
| `json` | cold | read again | 13.18 | 9.65 | 4.97 | 27.81 | 1.00 | 1.00 |  |
| `json` | cold | side table | 18.02 | 10.55 | 4.80 | 33.37 | 1.20 | 1.23 |  |
| `json` | cold | template tape | 13.47 | 1.45 | 0.68 | 15.59 | 0.56 | 0.63 |  |
| `json` | after an image | read again | 0.00 | 1.65 | 1.52 | 3.18 | 1.00 | 1.00 |  |
| `json` | after an image | side table | 0.00 | 1.73 | 1.41 | 3.13 | 0.99 | 1.00 |  |
| `json` | after an image | template tape | 0.00 | 0.29 | 0.19 | 0.48 | 0.15 | 0.15 |  |

## What each method keeps and moves

| Unit | Method | Entries kept | Side records | Members' types | KiB kept | Loads, M | Stores, M | Instantiated entries | Of them waiting | Their values filled in | KiB kept an instantiation |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `containers` | read again | 0 | 0 | 0 | 0 | 15.3 | 10.8 | 10,720 |  |  | 0.00 |
| `containers` | side table | 58,665 | 30,136 | 0 | 1988 | 17.4 | 11.9 | 10,720 |  |  | 0.83 |
| `containers` | template tape | 58,665 | 0 | 6,161 | 540 | 9.7 | 6.7 | 10,720 | 6856 | 776 | 0.23 |
| `regex` | read again | 0 | 0 | 0 | 0 | 18.6 | 13.2 | 24,839 |  |  | 0.00 |
| `regex` | side table | 62,755 | 31,300 | 0 | 2085 | 20.7 | 14.2 | 24,839 |  |  | 0.40 |
| `regex` | template tape | 62,755 | 0 | 5,996 | 575 | 10.5 | 7.2 | 24,839 | 16529 | 2328 | 0.11 |
| `ranges` | read again | 0 | 0 | 0 | 0 | 16.8 | 11.7 | 29,713 |  |  | 0.00 |
| `ranges` | side table | 63,929 | 32,940 | 0 | 2175 | 18.4 | 12.5 | 29,713 |  |  | 0.61 |
| `ranges` | template tape | 63,929 | 0 | 6,829 | 589 | 10.5 | 7.2 | 29,713 | 15544 | 2382 | 0.16 |
| `llvm` | read again | 0 | 0 | 0 | 0 | 33.6 | 24.1 | 31,727 |  |  | 0.00 |
| `llvm` | side table | 65,198 | 54,891 | 0 | 2876 | 36.7 | 25.6 | 31,727 |  |  | 0.27 |
| `llvm` | template tape | 65,198 | 0 | 15,108 | 632 | 13.2 | 9.0 | 31,727 | 20582 | 2745 | 0.06 |
| `json` | read again | 0 | 0 | 0 | 0 | 28.3 | 20.1 | 41,088 |  |  | 0.00 |
| `json` | side table | 104,663 | 54,442 | 0 | 3576 | 31.7 | 21.8 | 41,088 |  |  | 0.50 |
| `json` | template tape | 104,663 | 0 | 8,831 | 954 | 16.4 | 11.3 | 41,088 | 25981 | 2250 | 0.13 |

## Binding a definition's names, declarations and definitions together

| Unit | At the definition, M cycles | Later, with a limit | Later against at the definition | Worst and best placement |
| --- | ---: | ---: | ---: | ---: |
| `containers` | 23.67 | 22.54 | 0.952 | 0.981, 0.929 |
| `regex` | 22.45 | 21.55 | 0.960 | 0.985, 0.940 |
| `ranges` | 25.10 | 24.28 | 0.967 | 0.999, 0.954 |
| `llvm` | 34.16 | 33.24 | 0.973 | 1.017, 0.930 |
| `json` | 34.44 | 33.63 | 0.977 | 1.029, 0.945 |
