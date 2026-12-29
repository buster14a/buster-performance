# Recheck after the module move

Offline evidence for [buster #6949](https://github.com/buster14a/buster/pull/6949).
The [original experiment](../README.md) explains the archived Lua controls and the four link orders.
These runs use the new tree. No samples were taken on the 9700X.

| Input | Commit |
| --- | --- |
| Merge base | `8698b9cd514a3fc37ab6c3e1a821dffc10381995` |
| Shared sweep and trial link command | `7000ba52ac8aa0e466375d70e03a17266242c4fa` |
| Follow-up confined to `src/buster/tools/ci/changes.c` | `499c08e045c191aa1c1222811495bec844bc45db` |

## Four orders and the sweep build

The compiler now has 193 ordinary, 246 warm and 15 hot function symbols in the input sections
under test. Growing Clang's `.text.unlikely.` by either archived amount moved all 454 at
each of the eight pads in the default link. The three alternative orders held all 454
fixed in all 40 cold trials per order. Only `head` kept the 15 hot functions fixed
in the two additional p0 controls that grew `.text` and `.text.wf_warm_fe`.
Growing ordinary text still shifted all 246 warm functions.

Run [the same script](../reproduce.sh) from buster at `7000ba52a`. Its base link flags
are identical at `c9bc9002d` and `8698b9cd5`. See [movement.tsv](movement.tsv)
and [other-growth.tsv](other-growth.tsv) for the counts, [addresses.tsv](addresses.tsv)
for full addresses, [placements.txt](placements.txt) for the sweep checks and
[size.tsv](size.tsv) for the text sizes.

* [Relinking through the shared helper](relinks.txt) checked the seven sweep symbols
  and `wf_cc_start`. All eight had eight page offsets and at least four line offsets.
  None changed full address in any of the five growth tests at any pad.
* [The object check](objects.txt) found identical compiler output for all 1,878 units
  at both -O0 and -O2. The p0 comparison relinked the unchanged compiler object with
  each side's flags and reused the unchanged optimizing driver.
* [The build manifest](manifest) comes from `wf_bench --sweep build` on `7000ba52a`
  with all eight corpora and the merge base above. Its 16 driver hashes agree with
  the base and head arms of [links.sha256](links.sha256). The selector commit
  changes neither the controller nor either compiler. This identifies the binaries
  only. The slowest placement of every corpus must still pass the normal 1% gate.

## Targeted selection

With one filename at a time and the same base and head 9700x workflow, the
`pull_request` selection changed as follows. The selector self-test passed
1,018 checks at `499c08e04`.

| Path | Before | After |
| --- | --- | --- |
| `src/buster/base.h` | executable, foreign, import, link | executable, foreign, import, link, wavefront |
| `src/buster/app/cc.ld` | wavefront | wavefront |
| `src/buster/linker/write_impl.c` | executable, link | executable, link |
| `docs/commands/wavefront-timing.md` | none | none |

## M1 integration

[The separate two-copy experiment](m1/README.md) compares plain code and emitted
line tables using #6915's real debug object. It includes a test-only linker addition
and controls for the effect of changes in the plain source.
