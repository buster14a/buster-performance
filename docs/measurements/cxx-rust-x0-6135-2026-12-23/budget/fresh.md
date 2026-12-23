9 rounds at each of 8 placements. 4 KiB pages on demand, in the prototype's own layout.

| Unit | Method | User, M cycles | Kernel, M cycles | Kernel, of both |
| --- | --- | ---: | ---: | ---: |
| `containers` | reading again | 32.01 | **5.30** | 14% |
| `containers` | template tape | 25.97 | **5.54** | 18% |
| `regex` | reading again | 33.94 | **5.30** | 14% |
| `regex` | template tape | 25.52 | **5.51** | 18% |
| `ranges` | reading again | 33.75 | **5.39** | 14% |
| `ranges` | template tape | 27.20 | **5.64** | 17% |
| `llvm` | reading again | 63.83 | **6.75** | 10% |
| `llvm` | template tape | 41.82 | **6.81** | 14% |
| `json` | reading again | 49.49 | **6.15** | 11% |
| `json` | template tape | 37.20 | **6.47** | 15% |

| Unit | Pass | Tokens | User, cycles a token | Kernel |
| --- | --- | ---: | ---: | ---: |
| `containers` | declarations | 220,151 | 71.3 | 22.6 |
| `containers` | definitions | 135,937 | 60.9 | 2.3 |
| `containers` | plain | 12,438 | 65.9 | 2.7 |
| `regex` | declarations | 196,919 | 73.3 | 24.7 |
| `regex` | definitions | 142,158 | 61.3 | 2.3 |
| `regex` | plain | 12,015 | 65.1 | 2.0 |
| `ranges` | declarations | 230,247 | 69.7 | 21.5 |
| `ranges` | definitions | 149,420 | 61.6 | 2.4 |
| `ranges` | plain | 13,793 | 59.8 | 2.2 |
| `llvm` | declarations | 338,645 | 68.1 | 16.6 |
| `llvm` | definitions | 150,520 | 61.8 | 2.4 |
| `llvm` | plain | 100,075 | 57.5 | 2.2 |
| `json` | declarations | 301,803 | 66.9 | 17.9 |
| `json` | definitions | 244,479 | 55.5 | 2.2 |
| `json` | plain | 21,775 | 59.6 | 2.4 |
