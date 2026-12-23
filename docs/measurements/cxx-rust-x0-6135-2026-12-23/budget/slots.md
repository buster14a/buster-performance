9 rounds at each of 8 placements. The counters ran 100.00% of the time.

## Where the dispatch slots go

| Work | Cycles a token | Retired | Front end | Loads | Rest of the back end | Wrong path | Front end, cycles a token | Loads, cycles a token | Code lines from beyond L2, 1,000 tokens |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Text, 17 C++ units | 30.8 | 30% | **38%** | 13% | 6% | 14% | 11.6 | 3.9 | 42 |
| … lex | 15.5 | 26% | **42%** | 11% | 7% | 15% | 6.5 | 1.7 | 20 |
| … intern | 8.0 | 33% | **30%** | 13% | 6% | 18% | 2.4 | 1.1 | 5 |
| … pp | 6.8 | 33% | **38%** | 15% | 3% | 11% | 2.6 | 1.0 | 15 |
| … structure | 0.6 | 47% | **8%** | 6% | 37% | 2% | 0.0 | 0.0 | 1 |
| Text, `containers` | 33.0 | 24% | **44%** | 12% | 5% | 15% | 14.6 | 3.9 | 48 |
| Text, `llvm` | 32.7 | 27% | **40%** | 12% | 5% | 16% | 13.2 | 3.9 | 48 |
| Text, `sqlite3.c` | 28.0 | 26% | **37%** | 13% | 7% | 16% | 10.3 | 3.7 | 28 |
| Text, `raddbg_main.c` | 20.3 | 34% | **27%** | 21% | 8% | 11% | 5.4 | 4.3 | 26 |
| Text, `radbin_main.c` | 26.8 | 30% | **38%** | 15% | 6% | 12% | 10.1 | 4.0 | 36 |
| Reader: declarations, 5 units | 67.3 | 27% | **31%** | 29% | 3% | 10% | 20.7 | 19.3 | 6 |
| Reader: definitions, 5 units | 58.2 | 36% | **35%** | 14% | 2% | 13% | 20.2 | 8.1 | 3 |
| Reader: plain, 5 units | 59.7 | 38% | **30%** | 18% | 2% | 12% | 18.2 | 10.5 | 2 |
| Reader: class-instances, 5 units | 50.6 | 36% | **27%** | 25% | 3% | 8% | 13.6 | 12.6 | 7 |
| Reader: function-instances, 5 units | 52.9 | 40% | **30%** | 17% | 2% | 10% | 16.0 | 9.1 | 5 |
| Template tape: definitions, 5 units | 59.1 | 37% | **33%** | 15% | 2% | 13% | 19.5 | 8.9 | 3 |
| Template tape: class-instances, 5 units | 7.7 | 29% | **19%** | 35% | 4% | 14% | 1.4 | 2.7 | 1 |
| Template tape: function-instances, 5 units | 7.4 | 13% | **43%** | 21% | 3% | 20% | 3.2 | 1.6 | 0 |

## Fetching the lines of a name further on

| Pass | Unit | Cycles a token | With fetching | Ratio | Placements | From L2, 1,000 tokens | From L3 | Memory | With fetching: L2 | L3 | Memory |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| declarations | `containers` | 66.1 | 66.1 | **0.999** | 0.993 to 1.010 | 200 | 228 | 22 | 206 | 208 | 18 |
| declarations | `regex` | 65.8 | 66.9 | **1.017** | 1.014 to 1.023 | 201 | 224 | 20 | 209 | 205 | 17 |
| declarations | `ranges` | 65.3 | 66.1 | **1.013** | 1.003 to 1.020 | 206 | 227 | 23 | 210 | 203 | 20 |
| declarations | `llvm` | 69.8 | 69.6 | **1.000** | 0.990 to 1.003 | 212 | 204 | 32 | 217 | 190 | 25 |
| declarations | `json` | 65.9 | 66.1 | **1.001** | 0.988 to 1.014 | 179 | 201 | 28 | 186 | 185 | 23 |
| definitions | `containers` | 59.3 | 60.5 | **1.023** | 1.013 to 1.037 | 152 | 114 | 7 | 161 | 100 | 5 |
| definitions | `regex` | 59.5 | 60.7 | **1.026** | 1.005 to 1.030 | 151 | 112 | 6 | 159 | 94 | 5 |
| definitions | `ranges` | 60.0 | 61.5 | **1.026** | 1.005 to 1.036 | 167 | 127 | 8 | 177 | 109 | 6 |
| definitions | `llvm` | 60.8 | 62.5 | **1.026** | 1.008 to 1.030 | 150 | 120 | 10 | 161 | 106 | 8 |
| definitions | `json` | 53.8 | 55.4 | **1.032** | 1.012 to 1.039 | 115 | 87 | 7 | 127 | 77 | 5 |
| plain | `containers` | 66.5 | 68.2 | **1.024** | 1.006 to 1.037 | 250 | 209 | 10 | 254 | 198 | 9 |
| plain | `regex` | 65.4 | 67.4 | **1.031** | 1.020 to 1.041 | 243 | 195 | 9 | 241 | 189 | 9 |
| plain | `ranges` | 59.9 | 61.8 | **1.031** | 1.010 to 1.042 | 230 | 169 | 8 | 231 | 166 | 8 |
| plain | `llvm` | 57.8 | 59.1 | **1.022** | 1.008 to 1.027 | 199 | 142 | 9 | 202 | 121 | 7 |
| plain | `json` | 61.2 | 62.3 | **1.019** | 1.003 to 1.024 | 206 | 220 | 16 | 212 | 211 | 11 |
