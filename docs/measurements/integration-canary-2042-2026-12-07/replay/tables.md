| Trials | Planned | Valid | Acceptable | Regression | Inconclusive | Invalid or missing | Rate | Bound (one-sided, 1.25% tail) |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| A/A (false alerts) | 100 | 100 | 96 | 0 | 4 | 0 | 0% | ≤ 4.29% |
| 3% slowdown of `sqlite-object` (detections) | 50 | 50 | 0 | 47 | 3 | 0 | 94% | ≥ 81.79% |
| 3% slowdown of `lua-unit-object` (detections) | 50 | 50 | 0 | 48 | 2 | 0 | 96% | ≥ 84.72% |
| 3% slowdown of `lua-arithmetic` (detections) | 50 | 50 | 0 | 50 | 0 | 0 | 100% | ≥ 91.61% |

Reader: verdict `inconclusive`, candidate `acceptable`, calibration complete true, statistical targets met false, scope complete true, costs complete true; decision `informational_only`.

| Sentinel | Role | Comparisons | Verdicts | Effect, median [min, max] | Half-width, median (max) | Lowest lower bound | Control reach, max |
| --- | --- | --- | --- | --- | --- | --- | --- |
| `lua-arithmetic` | aa | 100 | pass=100 | -0.03% [-0.39, +0.34] | 0.44% (1.07) | -1.44% | 1.30% |
| `lua-arithmetic` | candidate | 1 | pass=1 | +0.04% [+0.04, +0.04] | 0.21% (0.21) | -0.18% | 0.33% |
| `lua-arithmetic` | slowdown-other | 100 | pass=100 | -0.01% [-0.40, +0.23] | 0.44% (0.78) | -0.96% | 0.93% |
| `lua-arithmetic` | slowdown-target | 50 | regression=50 | +2.92% [+2.69, +3.19] | 0.40% (0.67) | +2.04% | 0.82% |
| `lua-unit-object` | aa | 100 | inconclusive=3,pass=97 | +0.12% [-0.44, +0.33] | 0.77% (1.27) | -1.33% | 1.83% |
| `lua-unit-object` | candidate | 1 | pass=1 | -0.20% [-0.20, -0.20] | 0.57% (0.57) | -0.76% | 0.73% |
| `lua-unit-object` | slowdown-other | 100 | pass=100 | +0.11% [-0.26, +0.35] | 0.77% (1.20) | -1.30% | 1.33% |
| `lua-unit-object` | slowdown-target | 50 | inconclusive=2,regression=48 | +2.94% [+2.46, +3.19] | 0.79% (1.11) | +1.34% | 1.73% |
| `sqlite-object` | aa | 100 | inconclusive=1,pass=99 | -0.04% [-0.27, +0.39] | 0.44% (1.57) | -1.24% | 1.30% |
| `sqlite-object` | candidate | 1 | pass=1 | -0.03% [-0.03, -0.03] | 0.52% (0.52) | -0.55% | 0.43% |
| `sqlite-object` | slowdown-other | 100 | inconclusive=1,pass=99 | -0.04% [-0.51, +0.29] | 0.44% (1.02) | -1.25% | 1.60% |
| `sqlite-object` | slowdown-target | 50 | inconclusive=3,regression=47 | +3.06% [+2.67, +3.37] | 0.48% (1.18) | +1.63% | 2.73% |

| Sentinel | Unchanged comparisons | Effect detected in 50% / 90% / all | Largest effect passing in 90% / 50% |
| --- | --- | --- | --- |
| `lua-arithmetic` | 200 | 1.97% / 2.21% / 2.98% | 0.83% / 1.09% |
| `lua-unit-object` | 200 | 2.16% / 2.42% / 2.87% | 0.25% / 0.61% |
| `sqlite-object` | 200 | 1.99% / 2.25% / 2.78% | 0.78% / 1.07% |
