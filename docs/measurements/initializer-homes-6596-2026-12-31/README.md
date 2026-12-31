# PR #6895 (`codex/6596-initializer-homes`) 9700X Qualification (on `5a5e5d269`)

- **PR:** https://github.com/buster14a/buster/pull/6895
- **PR head:** `7af72d2ff7198ae1b9e894ea85fcfb34dbf2570a`
- **Base (`main`):** `5a5e5d269a4924ffbb626a9812caa23f045c1d57` (tree `a9f64d7f1f0c47024085afc8097c2c581b980e67`)
- **Synthetic merge commit:** `50691746862a5d3958ffcbca79e292d7aa1c07db` (tree `c1516a8aff7b6844c33ffd6f1672f84f9fc092e3`)
- **Profile:** `default` (`sqlite3,shell` for `buster-cc` and `buster-opt -O2`; 589 changed driver lines, neither lexer nor preprocessor; `headers` for `buster-cxx`) + generated-object equivalence (`samerun.sh`)

## Summary

| Driver | Manifest | Corpora | Mean | Slowest placement | Verdict |
| --- | --- | --- | --- | --- | --- |
| `buster-cc` | `dad6cb5d295be652` | `sqlite3`, `shell` | 1.0016, 1.0030 | 1.0053 | PASS (< 1%) |
| `buster-opt -O2` | `0306637e2415bc06` | `sqlite3`, `shell` | 0.9997, 1.0017 | 1.0060 | PASS (< 1%) |
| `buster-cxx` | `8f3d165213c4678c` | `headers` | 0.9989 | 1.0024 | PASS (< 1%) |
| Generated objects (`samerun.sh`) | `231d48784227c581` vs `b9c909c5b7ae3534` | speedtest1, lua, radbin (74 pairs) | — | 74 same, 0 different | PASS |
