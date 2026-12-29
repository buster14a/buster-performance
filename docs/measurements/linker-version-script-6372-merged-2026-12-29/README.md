# Version-script patterns after the merge with main ([buster#6372](https://github.com/buster14a/buster/issues/6372), [buster#6480](https://github.com/buster14a/buster/pull/6480))

Ryzen 7 9700X, 28 and 29 December 2026. Base `e0c6b1fbe` (main), head `31efed024`. The TensorFlow links from before the
merge are in [the earlier record](../linker-version-script-6372-2026-12-26).

- **Links without a version script:** `wf_bench --linker`, [the report](report.md). All 20 whole links and all 15 relinks
  are within 1%, and the whole links' outputs are the same files. Five rows needed the second look: `raddbg`, `synth_g` and `synthcpp_o` on
  the default lanes, and `text` and `fde` of `synth_o`. The raw samples are archived (`ARCHIVED.tsv`).
- **A generated shared library with a version script:** 240,000 names (`generate.py`), 24 patterns shaped like TensorFlow's
  (`generated.map`), run by `generated.sh` in one hold, one code placement ([log](generated.log)). Medians of six:
  564.0 to 25.2 ms on the default eight lanes, 1,260.2 to 98.6 ms on one lane. The two hashes at the log's end differ
  because the output's name is in the file; with one name the outputs are the same.
- **Not timed:** the head that was merged, `290207278`, which has main's buster#6630, #6670 and #6685 too.

`random_links.py` compares two linkers over random objects with `.symver` definitions and random scripts. It found that
the merge with buster#6446 lost versioned exports of PIEs, before the fix in `94f1d8429`. Its paths are the session's.
