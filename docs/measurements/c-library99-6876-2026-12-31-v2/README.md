# PR #6893 (`codex/c-library99-6876`) 9700X Qualification (on `d49b4c67c`)

- **PR:** https://github.com/buster14a/buster/pull/6893
- **PR head:** `7b752d947c48783bf66d2fd84b8297b3bc606493`
- **Base (`main`):** `d49b4c67ccd71635eb22c2e81bf0d250dbf24956` (tree `6331c2a3b8eaca38eab564aa64c348afdb312cbf`)
- **Synthetic merge commit:** `894c4afb1542bb05930caf8bba98853d861f07c9` (tree `a9f64d7f1f0c47024085afc8097c2c581b980e67`)
- **Profile:** `default` (`sqlite3,shell` for `buster-cc` and `buster-opt -O2`; `headers` for `buster-cxx`) + generated-object equivalence (`samerun.sh`)

## Summary

| Driver | Manifest | Corpora | Mean | Slowest placement | Verdict |
| --- | --- | --- | --- | --- | --- |
| `buster-cc` | `a9be19190b657d36` | `sqlite3`, `shell` | 1.0000, 0.9994 | 1.0042 | PASS (< 1%) |
| `buster-opt -O2` | `95c2fbdbbbae97ae` | `sqlite3`, `shell` | 1.0001, 1.0002 | 1.0028 | PASS (< 1%) |
| `buster-cxx` | `8e39b1eb6bc9e129` | `headers` | 1.0014 | 1.0027 | PASS (< 1%) |
| Generated objects (`samerun.sh`) | `9d16d6b2ec8a1b4d` vs `231d48784227c581` | speedtest1, lua, radbin (74 pairs) | — | 74 same, 0 different | PASS |
