# Wavefront: small diagnostics, #6062 and #6422 (buster PR 6650)

`wf_bench --sweep` on the 9700X, base `bf6e5c289`, measured head `2225d0b61`, 2026-12-28. The PR's final head `86c454cc8`
adds tests only. Both drivers are within the 1% gate.

| driver | sweep | mean sqlite3 / shell | slowest placement |
| --- | --- | --- | --- |
| `buster-cc` (`cc/`) | `672be6406d703dac` | 0.9991 / 0.9994 | 1.0056 |
| `buster-opt -O2` (`opt/`) | `098185f95777a723` | 1.0003 / 1.0011 | 1.0042 |

Each directory has the report, raw results, manifest, revisions and the `--check-placements` lines of its build.

## The one modified binary, `buster-cc` head at pad 3696

On the exact head, `--check-placements` refused the head's `buster-cc`: pads 0 and 3696 shared `addr & 0xfff` for
`wf_handle_directive` (`0xed0`) and `wf_warp_inactive_if` (`0xce0`). The head of the `buster-cc` sweep is therefore a local
commit, `9144598d0`, which adds 64 bytes of cold padding under `#if BUSTER_WF_HOT_PAD_BYTES == 3696` (`cc/pad-shim.py`
makes the edit). The base is exact. Compared byte for byte with the drivers built from the exact commits:

- base: all 8 identical;
- head: pads 0, 528, 1056, 1584, 2112, 2640 and 3168 identical; pad 3696 differs.

So head p3696 is not the submitted code's layout. Its ratios are 0.9985 (sqlite3) and 0.9980 (shell); the other seven
placements alone give means within 0.0003 of the table's and the same slowest placement.

The `buster-opt` sweep used the exact commits.
