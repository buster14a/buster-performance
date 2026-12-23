7 runs at each of 8 placements. The counters ran 100.00% of the time.

## Rates of reading

| Unit | Pass | Tokens | Cycles a token | Placements | Instructions | Mispredicts | Op-cache misses | L1I misses | From L2 | From L3 | Memory |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `containers` | declarations | 220,151 | **65.8** | 65.1 to 66.3 | 155 | 0.46 | 5.27 | 4.05 | 200 | 227 | 21 |
| `containers` | definitions | 135,937 | **57.6** | 56.9 to 58.3 | 177 | 0.55 | 4.90 | 3.50 | 155 | 113 | 6 |
| `containers` | plain | 12,438 | **64.8** | 63.7 to 65.4 | 191 | 0.60 | 5.21 | 3.48 | 254 | 207 | 10 |
| `containers` | class-instances | 106,430 | **52.0** | 51.4 to 52.7 | 164 | 0.34 | 4.02 | 3.11 | 304 | 132 | 8 |
| `containers` | function-instances | 26,814 | **60.0** | 59.3 to 60.7 | 180 | 0.52 | 5.83 | 3.95 | 325 | 198 | 7 |
| `regex` | declarations | 196,919 | **64.3** | 63.8 to 64.8 | 156 | 0.49 | 5.44 | 4.13 | 202 | 223 | 19 |
| `regex` | definitions | 142,158 | **57.8** | 57.2 to 58.6 | 173 | 0.58 | 5.01 | 3.51 | 154 | 111 | 6 |
| `regex` | plain | 12,015 | **63.1** | 62.4 to 63.8 | 192 | 0.58 | 5.00 | 3.35 | 248 | 192 | 8 |
| `regex` | class-instances | 130,298 | **47.4** | 47.1 to 47.7 | 155 | 0.29 | 3.80 | 2.90 | 420 | 96 | 7 |
| `regex` | function-instances | 67,084 | **51.7** | 51.1 to 52.4 | 177 | 0.37 | 4.95 | 3.24 | 418 | 115 | 4 |
| `ranges` | declarations | 230,247 | **63.3** | 62.7 to 64.3 | 154 | 0.46 | 5.50 | 4.12 | 204 | 226 | 23 |
| `ranges` | definitions | 149,420 | **57.8** | 57.0 to 58.6 | 178 | 0.55 | 5.03 | 3.51 | 169 | 127 | 7 |
| `ranges` | plain | 13,793 | **57.8** | 57.1 to 58.6 | 184 | 0.50 | 4.34 | 3.00 | 223 | 166 | 8 |
| `ranges` | class-instances | 77,785 | **48.6** | 48.3 to 49.3 | 150 | 0.32 | 4.10 | 3.02 | 395 | 116 | 10 |
| `ranges` | function-instances | 69,799 | **51.6** | 51.1 to 52.2 | 178 | 0.38 | 4.81 | 3.17 | 296 | 95 | 4 |
| `llvm` | declarations | 338,645 | **66.6** | 66.1 to 67.5 | 152 | 0.47 | 5.13 | 4.11 | 212 | 206 | 29 |
| `llvm` | definitions | 150,520 | **58.9** | 58.3 to 59.6 | 171 | 0.60 | 5.00 | 3.48 | 156 | 120 | 9 |
| `llvm` | plain | 100,075 | **55.9** | 55.4 to 56.5 | 183 | 0.44 | 4.11 | 2.89 | 197 | 144 | 8 |
| `llvm` | class-instances | 401,164 | **49.3** | 49.0 to 49.8 | 162 | 0.28 | 3.99 | 2.98 | 416 | 91 | 8 |
| `llvm` | function-instances | 88,707 | **50.7** | 50.2 to 51.2 | 174 | 0.34 | 4.27 | 2.97 | 352 | 101 | 4 |
| `json` | declarations | 301,803 | **65.6** | 64.2 to 68.8 | 156 | 0.42 | 4.83 | 3.72 | 178 | 198 | 29 |
| `json` | definitions | 244,479 | **52.2** | 51.5 to 52.8 | 170 | 0.45 | 4.15 | 2.98 | 119 | 88 | 6 |
| `json` | plain | 21,775 | **58.9** | 58.0 to 59.6 | 179 | 0.51 | 4.32 | 3.00 | 207 | 217 | 15 |
| `json` | class-instances | 189,821 | **49.2** | 48.6 to 49.7 | 157 | 0.28 | 3.87 | 2.90 | 400 | 106 | 10 |
| `json` | function-instances | 98,460 | **48.8** | 48.4 to 49.3 | 171 | 0.36 | 3.98 | 2.78 | 254 | 91 | 3 |

The last three are fills for 1,000 tokens.

## The ceiling: what instantiating by reading again costs

| Unit | When | Classes | Their members, M cycles | Functions | Their bodies, M cycles | Together | Settled calls | At 1,000 cycles each | Plan's budget | Share | With the charge |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `containers` | cold | 1,527 | 5.53 | 856 | 1.61 | 7.14 | 409 | 0.41 | 46.3 | 15.4% | 16.2% |
| `containers` | after an image | 614 | 2.15 | 414 | 0.82 | 2.96 | 117 | 0.12 | 7.2 | 41.1% | 42.1% |
| `regex` | cold | 2,860 | 6.18 | 2,392 | 3.47 | 9.65 | 866 | 0.87 |  |  |  |
| `regex` | after an image | 1,867 | 3.86 | 1,816 | 2.73 | 6.60 | 589 | 0.59 |  |  |  |
| `ranges` | cold | 2,426 | 3.78 | 1,154 | 3.60 | 7.39 | 1,131 | 1.13 |  |  |  |
| `ranges` | after an image | 736 | 1.14 | 188 | 0.46 | 1.60 | 54 | 0.05 |  |  |  |
| `llvm` | cold | 7,077 | 19.79 | 3,651 | 4.50 | 24.29 | 1,268 | 1.27 | 87.3 | 27.8% | 28.9% |
| `llvm` | after an image | 82 | 0.40 | 50 | 0.16 | 0.56 | 53 | 0.05 | 3.0 | 18.7% | 20.1% |
| `json` | cold | 5,042 | 9.33 | 2,135 | 4.81 | 14.14 | 1,384 | 1.38 |  |  |  |
| `json` | after an image | 687 | 0.89 | 296 | 1.13 | 2.02 | 501 | 0.50 |  |  |  |

## The three methods, M cycles

| Unit | When | Method | Definitions | Classes | Functions | All three | Against reading again | Worst placement | Share of the budget saved |
| --- | --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `containers` | cold | read again | 7.82 | 5.53 | 1.61 | 14.97 | 1.00 | 1.00 |  |
| `containers` | cold | side table | 10.72 | 6.02 | 1.54 | 18.28 | 1.22 | 1.24 | -7.2% |
| `containers` | cold | template tape | 7.52 | 1.05 | 0.11 | 8.67 | 0.58 | 0.59 | 13.6% |
| `containers` | after an image | read again | 0.00 | 2.15 | 0.82 | 2.96 | 1.00 | 1.00 |  |
| `containers` | after an image | side table | 0.00 | 2.37 | 0.96 | 3.33 | 1.12 | 1.13 | -5.1% |
| `containers` | after an image | template tape | 0.00 | 0.47 | 0.01 | 0.48 | 0.16 | 0.16 | 34.4% |
| `regex` | cold | read again | 8.21 | 6.18 | 3.47 | 17.86 | 1.00 | 1.00 |  |
| `regex` | cold | side table | 11.48 | 6.78 | 3.26 | 21.52 | 1.20 | 1.22 |  |
| `regex` | cold | template tape | 8.41 | 1.09 | 0.20 | 9.69 | 0.54 | 0.55 |  |
| `regex` | after an image | read again | 0.00 | 3.86 | 2.73 | 6.60 | 1.00 | 1.00 |  |
| `regex` | after an image | side table | 0.00 | 4.25 | 3.21 | 7.47 | 1.13 | 1.14 |  |
| `regex` | after an image | template tape | 0.00 | 0.69 | 0.04 | 0.72 | 0.11 | 0.11 |  |
| `ranges` | cold | read again | 8.64 | 3.78 | 3.60 | 16.03 | 1.00 | 1.00 |  |
| `ranges` | cold | side table | 12.57 | 4.17 | 3.01 | 19.75 | 1.23 | 1.25 |  |
| `ranges` | cold | template tape | 9.14 | 0.71 | 0.15 | 10.00 | 0.62 | 0.64 |  |
| `ranges` | after an image | read again | 0.00 | 1.14 | 0.46 | 1.60 | 1.00 | 1.00 |  |
| `ranges` | after an image | side table | 0.00 | 1.25 | 0.55 | 1.80 | 1.13 | 1.14 |  |
| `ranges` | after an image | template tape | 0.00 | 0.23 | 0.01 | 0.24 | 0.15 | 0.15 |  |
| `llvm` | cold | read again | 8.87 | 19.79 | 4.50 | 33.16 | 1.00 | 1.00 |  |
| `llvm` | cold | side table | 13.87 | 22.28 | 4.68 | 40.83 | 1.23 | 1.26 | -8.8% |
| `llvm` | cold | template tape | 10.07 | 3.05 | 0.31 | 13.43 | 0.40 | 0.47 | 22.6% |
| `llvm` | after an image | read again | 0.00 | 0.40 | 0.16 | 0.56 | 1.00 | 1.00 |  |
| `llvm` | after an image | side table | 0.00 | 0.44 | 0.19 | 0.63 | 1.12 | 1.14 | -2.2% |
| `llvm` | after an image | template tape | 0.00 | 0.07 | 0.00 | 0.08 | 0.14 | 0.14 | 16.1% |
| `json` | cold | read again | 12.75 | 9.33 | 4.81 | 26.89 | 1.00 | 1.00 |  |
| `json` | cold | side table | 17.78 | 10.44 | 4.62 | 32.83 | 1.22 | 1.25 |  |
| `json` | cold | template tape | 13.24 | 1.53 | 0.26 | 15.04 | 0.56 | 0.57 |  |
| `json` | after an image | read again | 0.00 | 0.89 | 1.13 | 2.02 | 1.00 | 1.00 |  |
| `json` | after an image | side table | 0.00 | 0.96 | 1.31 | 2.28 | 1.13 | 1.15 |  |
| `json` | after an image | template tape | 0.00 | 0.17 | 0.01 | 0.18 | 0.09 | 0.09 |  |

## What each method keeps and moves

| Unit | Method | Entries kept | Side records | Members' types | KiB kept | Loads, M | Stores, M | Instantiated entries | KiB kept an instantiation |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `containers` | read again | 0 | 0 | 0 | 0 | 15.0 | 10.8 | 10,720 | 0.00 |
| `containers` | side table | 58,665 | 30,377 | 0 | 1996 | 17.0 | 11.8 | 10,720 | 0.84 |
| `containers` | template tape | 58,665 | 0 | 6,161 | 540 | 9.2 | 6.6 | 10,720 | 0.23 |
| `regex` | read again | 0 | 0 | 0 | 0 | 18.2 | 13.1 | 24,839 | 0.00 |
| `regex` | side table | 62,755 | 31,716 | 0 | 2098 | 20.1 | 14.1 | 24,839 | 0.40 |
| `regex` | template tape | 62,755 | 0 | 5,996 | 575 | 9.8 | 6.9 | 24,839 | 0.11 |
| `ranges` | read again | 0 | 0 | 0 | 0 | 16.3 | 11.7 | 29,713 | 0.00 |
| `ranges` | side table | 63,929 | 33,191 | 0 | 2183 | 17.8 | 12.3 | 29,713 | 0.61 |
| `ranges` | template tape | 63,929 | 0 | 6,829 | 589 | 9.8 | 7.0 | 29,713 | 0.16 |
| `llvm` | read again | 0 | 0 | 0 | 0 | 33.2 | 24.1 | 31,727 | 0.00 |
| `llvm` | side table | 65,208 | 55,365 | 0 | 2891 | 36.0 | 25.5 | 31,727 | 0.27 |
| `llvm` | template tape | 65,208 | 0 | 15,108 | 632 | 12.4 | 8.7 | 31,727 | 0.06 |
| `json` | read again | 0 | 0 | 0 | 0 | 27.6 | 20.0 | 41,088 | 0.00 |
| `json` | side table | 104,663 | 55,087 | 0 | 3596 | 30.8 | 21.6 | 41,088 | 0.50 |
| `json` | template tape | 104,663 | 0 | 8,831 | 954 | 15.4 | 11.0 | 41,088 | 0.13 |

## Binding a definition's names, declarations and definitions together

| Unit | At the definition, M cycles | Later, with a limit | Later against at the definition | Worst and best placement |
| --- | ---: | ---: | ---: | ---: |
| `containers` | 22.29 | 21.58 | 0.968 | 0.978, 0.959 |
| `regex` | 21.25 | 20.71 | 0.975 | 0.982, 0.968 |
| `ranges` | 23.79 | 23.02 | 0.967 | 0.972, 0.961 |
| `llvm` | 32.67 | 32.01 | 0.980 | 1.035, 0.968 |
| `json` | 32.80 | 32.03 | 0.977 | 0.986, 0.972 |
