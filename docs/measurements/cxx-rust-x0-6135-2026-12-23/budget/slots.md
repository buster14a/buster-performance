9 rounds at each of 8 placements. The counters ran 100.00% of the time.

## Where the dispatch slots go

| Work | Cycles a token | Retired | Front end | Loads | Rest of the back end | Wrong path | Front end, cycles a token | Loads, cycles a token | Code lines from beyond L2, 1,000 tokens |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Text, 17 C++ units | 30.8 | 30% | **37%** | 13% | 6% | 14% | 11.6 | 3.9 | 40 |
| … lex | 15.4 | 26% | **42%** | 11% | 7% | 15% | 6.5 | 1.7 | 20 |
| … intern | 8.0 | 33% | **30%** | 13% | 6% | 18% | 2.4 | 1.1 | 4 |
| … pp | 6.8 | 33% | **39%** | 15% | 3% | 11% | 2.6 | 1.0 | 15 |
| … structure | 0.6 | 47% | **8%** | 6% | 37% | 2% | 0.0 | 0.0 | 1 |
| Text, `containers` | 33.0 | 24% | **44%** | 12% | 5% | 15% | 14.6 | 3.9 | 47 |
| Text, `llvm` | 32.8 | 27% | **40%** | 12% | 5% | 16% | 13.2 | 3.9 | 49 |
| Text, `sqlite3.c` | 27.9 | 26% | **37%** | 13% | 7% | 17% | 10.3 | 3.7 | 27 |
| Text, `raddbg_main.c` | 20.3 | 34% | **27%** | 21% | 8% | 11% | 5.4 | 4.2 | 24 |
| Text, `radbin_main.c` | 26.8 | 30% | **38%** | 15% | 6% | 12% | 10.1 | 4.0 | 32 |
| Reader: declarations, 5 units | 66.1 | 27% | **29%** | 30% | 3% | 11% | 19.2 | 19.5 | 6 |
| Reader: definitions, 5 units | 56.4 | 36% | **33%** | 15% | 2% | 13% | 18.6 | 8.5 | 3 |
| Reader: plain, 5 units | 58.0 | 38% | **28%** | 19% | 2% | 12% | 16.5 | 11.1 | 2 |
| Reader: class-instances, 5 units | 49.5 | 37% | **25%** | 26% | 4% | 9% | 12.2 | 12.8 | 7 |
| Reader: function-instances, 5 units | 51.2 | 40% | **28%** | 19% | 2% | 11% | 14.3 | 9.6 | 5 |
| Template tape: definitions, 5 units | 57.8 | 37% | **32%** | 16% | 2% | 13% | 18.6 | 9.1 | 3 |
| Template tape: class-instances, 5 units | 8.0 | 27% | **18%** | 37% | 4% | 14% | 1.4 | 3.0 | 1 |
| Template tape: function-instances, 5 units | 2.9 | 18% | **21%** | 45% | 6% | 11% | 0.6 | 1.3 | 0 |

## Fetching the lines of a name further on

| Pass | Unit | Cycles a token | With fetching | Ratio | Placements | From L2, 1,000 tokens | From L3 | Memory | With fetching: L2 | L3 | Memory |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| declarations | `containers` | 67.2 | 65.4 | **0.972** | 0.958 to 0.978 | 201 | 223 | 26 | 207 | 206 | 18 |
| declarations | `regex` | 64.6 | 66.1 | **1.020** | 1.014 to 1.030 | 204 | 223 | 20 | 210 | 205 | 17 |
| declarations | `ranges` | 64.2 | 65.4 | **1.016** | 1.013 to 1.028 | 206 | 226 | 23 | 211 | 201 | 20 |
| declarations | `llvm` | 67.9 | 68.4 | **1.007** | 0.989 to 1.013 | 213 | 207 | 28 | 217 | 189 | 25 |
| declarations | `json` | 64.4 | 65.4 | **1.014** | 1.002 to 1.026 | 180 | 201 | 27 | 185 | 184 | 23 |
| definitions | `containers` | 57.8 | 59.0 | **1.026** | 1.014 to 1.032 | 157 | 113 | 7 | 164 | 98 | 5 |
| definitions | `regex` | 57.8 | 59.4 | **1.028** | 1.022 to 1.035 | 155 | 112 | 6 | 164 | 94 | 5 |
| definitions | `ranges` | 58.4 | 59.6 | **1.026** | 1.014 to 1.035 | 169 | 128 | 7 | 178 | 107 | 5 |
| definitions | `llvm` | 59.4 | 60.9 | **1.029** | 1.014 to 1.040 | 155 | 120 | 8 | 167 | 105 | 8 |
| definitions | `json` | 52.3 | 54.0 | **1.040** | 1.028 to 1.042 | 121 | 88 | 5 | 131 | 77 | 5 |
| plain | `containers` | 64.8 | 65.8 | **1.020** | 1.004 to 1.030 | 255 | 204 | 11 | 254 | 193 | 9 |
| plain | `regex` | 63.2 | 65.0 | **1.028** | 1.017 to 1.038 | 249 | 191 | 8 | 248 | 183 | 8 |
| plain | `ranges` | 58.0 | 59.9 | **1.034** | 1.018 to 1.040 | 221 | 168 | 8 | 229 | 160 | 8 |
| plain | `llvm` | 56.1 | 57.3 | **1.023** | 1.011 to 1.032 | 198 | 145 | 7 | 202 | 122 | 7 |
| plain | `json` | 58.9 | 60.2 | **1.024** | 1.008 to 1.031 | 205 | 218 | 12 | 213 | 206 | 10 |
