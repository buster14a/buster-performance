11 rounds at each of 8 placements. 4 KiB pages on demand, in the prototype's own layout.

| Unit | Method | User, M cycles | Kernel, M cycles | Kernel, of both |
| --- | --- | ---: | ---: | ---: |
| `containers` | reading again | 30.74 | **5.12** | 14% |
| `containers` | template tape | 24.86 | **5.38** | 18% |
| `regex` | reading again | 32.68 | **5.12** | 14% |
| `regex` | template tape | 24.39 | **5.39** | 18% |
| `ranges` | reading again | 32.51 | **5.22** | 14% |
| `ranges` | template tape | 26.14 | **5.51** | 17% |
| `llvm` | reading again | 62.31 | **6.67** | 10% |
| `llvm` | template tape | 40.83 | **6.67** | 14% |
| `json` | reading again | 48.01 | **5.98** | 11% |
| `json` | template tape | 35.77 | **6.32** | 15% |

| Unit | Pass | Tokens | User, cycles a token | Kernel |
| --- | --- | ---: | ---: | ---: |
| `containers` | declarations | 220,151 | 68.6 | 22.0 |
| `containers` | definitions | 135,937 | 58.8 | 2.3 |
| `containers` | plain | 12,438 | 64.0 | 2.7 |
| `regex` | declarations | 196,919 | 70.6 | 24.0 |
| `regex` | definitions | 142,158 | 59.6 | 2.3 |
| `regex` | plain | 12,015 | 63.3 | 2.2 |
| `ranges` | declarations | 230,247 | 67.9 | 21.1 |
| `ranges` | definitions | 149,420 | 59.7 | 2.3 |
| `ranges` | plain | 13,793 | 58.0 | 2.1 |
| `llvm` | declarations | 338,645 | 67.0 | 16.2 |
| `llvm` | definitions | 150,520 | 60.5 | 2.4 |
| `llvm` | plain | 100,075 | 56.5 | 2.2 |
| `json` | declarations | 301,803 | 65.1 | 17.5 |
| `json` | definitions | 244,479 | 53.9 | 2.2 |
| `json` | plain | 21,775 | 57.8 | 2.3 |
