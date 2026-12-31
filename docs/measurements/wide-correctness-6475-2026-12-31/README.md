# PR #6522 (`openai-dot-high/6475-wide-correctness`) 9700X Qualification (on `00c4f1354`)

- **PR:** https://github.com/buster14a/buster/pull/6522
- **PR head:** `68f5970be146836956a88b72e3c9cb0231de6ab0`
- **Base (`main`):** `00c4f13545d6069dea482620e79df6b9d09d778f` (tree `c1516a8aff7b6844c33ffd6f1672f84f9fc092e3`)
- **Synthetic merge commit:** `5258641aeb353b437ec008767ab59bad2867cd68` (tree `ea6109374d5db50ff94a8a8a7c79ac022ff44b61`)
- **Profile:** `default` (`sqlite3,shell` for `buster-cc` and `buster-opt -O2`; 347 changed driver lines, neither lexer nor preprocessor; `headers` for `buster-cxx`) + generated-object equivalence (`samerun.sh`)

## Summary

| Driver | Manifest | Corpora | Mean | Slowest placement | Verdict |
| --- | --- | --- | --- | --- | --- |
| `buster-cc` | `761397a2a04e8aa6` | `sqlite3`, `shell` | 1.0022, 0.9989 | 1.0058 | PASS (< 1%) |
| `buster-opt -O2` | `d06d548115de6b81` | `sqlite3`, `shell` | 1.0009, 1.0016 | 1.0081 | PASS (< 1%) |
| `buster-cxx` | `e42f2dd135bcf366` | `headers` | 1.0007 | 1.0065 | PASS (< 1%) |
| Generated objects (`samerun.sh`) | `b9c909c5b7ae3534` vs `f70e7174b4531744` | speedtest1, lua, radbin (74 pairs) | — | 74 same, 0 different | PASS |
