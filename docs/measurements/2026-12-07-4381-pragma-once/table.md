| unit | base (origin/main) | fix (this PR) |
| --- | ---: | ---: |
| #pragma once, 1,000 headers | 4.1 M | 2.4 M |
| guarded, 1,000 | 2.2 M | 2.2 M |
| #pragma once, 4,000 | 35.6 M | 8.3 M |
| guarded, 4,000 | 8.5 M | 8.5 M |
| #pragma once, 16,000 | 470.0 M | 35.4 M |
| guarded, 16,000 | 34.7 M | 35.3 M |
| 4 `#pragma once` + 2,000 guarded, one unit | 4.5 M | 4.6 M |
| `--no-tape`, #pragma once, 16,000 | 99.6 M | 88.3 M |
