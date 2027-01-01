### One process per file

| Workload | Slowest deciding ratio | Pad | Mean extra faults per file |
|---|---:|---:|---:|
| `int x;` | 1.009410 | 2112 | 0.0000 |
| ctest220, 220 fresh processes | 1.009766 | 1056 | −0.0014 |

Both passed the prespecified wall-time rule after mandatory four-set retests. At pad 528 the tiny source went from 1.010242 to 1.001097. At pad 1056 ctest220 went from 1.010290 to 1.009766. At that closest point the between-files 95% interval was **1.00807–1.01147** and the between-rounds interval was **1.00829–1.01099**. Both cross 1.01. This is a narrow measured pass, with limited precision for fresh placements.

Live had added 0.4555 faults per ctest file. With private constants the final per-pad differences range from −0.00625 to +0.00170 per file, including three slightly positive observations. The identical-binary control averaged −0.00163. There is no measurable systematic increase here. The data cannot show that every individual file or pad avoided extra faults. The [preflight](small-final/preflight.txt) and [postflight](small-final/postflight.txt) each verified 7,072 exact ELF objects, four builds × eight pads × 221 inputs. [Full per-attempt ledger](small-final/runs/locks-ledger.tsv) · [all unrounded comparisons](../review.txt).
