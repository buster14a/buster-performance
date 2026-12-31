# PR #6914 (`codex/c-exp10-6896`) 9700X Qualification (`text` profile on `121f20e2c`)

- **PR:** https://github.com/buster14a/buster/pull/6914
- **PR head:** `7c859cc6b051709ba7f99327b319e9929101b649`
- **Base (`main`):** `121f20e2cd45f65504e7a6a24e8e15cac48b23d1` (tree `ea6109374d5db50ff94a8a8a7c79ac022ff44b61`)
- **Synthetic merge commit:** `e6bcd38b266f5020743cb1476d4c4b1e7885395d` (tree `b498f8b3eaf41a8133524889f83908f91e3d3951`)
- **Profile:** `text` (`sqlite3,shell,lua33,musl1336,ctest220` for `buster-cc` and `buster-opt -O2`, required because `src/buster/compiler/intern.c` is in `qf_text_sources`; `headers` for `buster-cxx`) + generated-object equivalence (`samerun.sh`)

## Summary

| Driver | Manifest | Corpora | Slowest placement | Verdict |
| --- | --- | --- | --- | --- |
| `buster-cc` | `289a1fa1754455e8` | `sqlite3,shell,lua33,musl1336,ctest220` (40 cells) | 1.0035 | PASS (< 1%) |
| `buster-opt -O2` | `0d6abb9fc6bfbbb4` | `sqlite3,shell,lua33,musl1336,ctest220` (40 cells) | 1.0059 | PASS (< 1%) |
| `buster-cxx` | `c42056b4084ace6d` | `headers` (8 cells) | 1.0077 | PASS (< 1%) |
| Generated objects (`samerun.sh`) | `f70e7174b4531744` vs `aa8379ad1f6c7c77` | speedtest1, lua, radbin (74 pairs) | 74 same, 0 different | PASS |
