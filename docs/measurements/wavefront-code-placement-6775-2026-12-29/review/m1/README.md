# Two-copy control for #6915

[Review request](https://github.com/buster14a/buster/pull/6949#issuecomment-8189526429).
This is an offline integration test on the earlier M1 source. The production change
in #6949 has a single compiler object. The debug renamer, second object and
[additional linker sections](dbg.ld) are confined to this experiment.

## What changed

I used the same pad and plain object for five links at each of the eight placements.
The sweep and the cold-growth relink both append the real renamed debug object
after the plain one on the M1 side. The pre-M1 side has no debug object.
Each side reads its own flags. The scratch integration keeps the shared debug object
until the last trial. The comparator reads exactly each function's symbol size at
its full address in an executable ELF load segment, including relocated bytes.

| Image | Inputs and link script |
| --- | --- |
| `plain` | M1 plain object with #6949's `cc.ld` |
| `buster-cc` | Same plus M1 debug object, compiled with `BUSTER_WF_DBG=1` and renamed by `--rename-dbg-obj` |
| `dbg4160` | As above with 4,160 additional bytes in the debug object's `.text.wf_dbg_unlikely._z` |
| `wf_cc_dbg.joint` | Both objects, appending `dbg.ld` to `cc.ld` |
| `dbg4160.joint` | Both objects with the same debug growth and the added script |

The script places renamed debug text, read-only data, writable data and BSS after
the plain BSS. Page boundaries separate the segment permissions. With no debug
object the extra script produced an identical executable at every pad.
The unmodified script already isolated the addresses. They alone miss changes
to instruction bytes when data moves. For example, a RIP-relative load at
`wf_lower_function+0x19c` in the p0 link changed its displacement.

## Results

[Raw comparisons](joint.tsv) cover all 228 hot and warm functions plus
`wf_cc_start`. The nine are the seven sweep functions, `wf_lower_function` and
`wf_cc_start`. A byte counts if it differs or is present in just one body.

| p0 comparison | Addresses moved out of 229 | Changed bytes in nine functions | Changed bytes in 229 functions |
| --- | ---: | ---: | ---: |
| Add debug with #6949 alone | 0 | 813 | 4,367 |
| Grow that debug object | 0 | 319 | 1,531 |
| Add debug with both scripts | 0 | 0 | 0 |
| Add grown debug with both scripts | 0 | 0 | 0 |
| Grow debug with both scripts | 0 | 0 | 0 |

All three comparisons with both scripts gave zero differences at every pad.
[The separate relinks](relinks.txt) also grew five sections or lengths on the
plain side with a real debug object linked. The eight checked addresses held
at all eight pads.

Each two-copy link, including the last plain-side growth trial at each pad, must
have a strong `T wf_cc_dbg_run`, no writable executable load segment, and produce
a valid object for `-g1 -c line.c`. [The line checks](line.tsv) require
`llvm-dwarfdump --verify` and statement rows for lines 710, 711 and 712 at file
index 1, named `check-6775.c`. The debug outputs match byte for byte within
each placement. Both joint links also match the plain compiler's non-debug output.
The p0 [joint](wf_cc_dbg.joint.fixtures) and [grown](dbg4160.joint.fixtures) drivers
passed M1's full debug fixtures, including the linker checks.

**Scope.** Holding the plain object fixed isolates the effect of the second copy.
[Changing the plain source](source.tsv) from the pre-M1 revision to M1 itself
moved three of the nine and changed 546 bytes at p0 and 541 at p528, even when
linking only the plain object. Repeat these controls on the eventual integrated
source. No timing or code identity across source revisions follows from this test.

## Reproduce

Use the pinned Clang and build tools, GNU ld, lld and Python 3. From buster,
with the commits below available and a built `buster-ld`, run

```sh
bash /path/to/this/m1/reproduce.sh /path/to/empty/output /path/to/buster-ld
```

* M1 is `744e18583d4b9c126f068af53d27be0e6a6d588c` from [#6915](https://github.com/buster14a/buster/pull/6915).
  The earlier source is `ec705ec455703c51f87d8d6204a8f41631505d22`.
* The link flags, `cc.ld` and two benchmark helpers come from
  `7000ba52ac8aa0e466375d70e03a17266242c4fa`. The [scratch patch](test.patch)
  joins these helpers to M1's debug preparation and cleanup in the extracted tree.
  [check.c](check.c) invokes the driver builder and cold tests. It retains objects
  for [verify.sh](verify.sh) and [compare.py](compare.py).
* [joint.sha256](joint.sha256) identifies the 40 linked drivers. Static libraries
  and local tool versions can affect the hashes.
