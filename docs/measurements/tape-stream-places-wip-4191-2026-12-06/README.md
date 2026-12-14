# Slice 2 of the stream sink, places: handoff probes (buster#4191, 2026-12-06)

Not a measurement: the probe units with which slice 2 (places) of
[buster#4191](https://github.com/buster14a/buster/issues/4191)'s plan was
checked so far, kept for the session that picks the work up.

- `probes/p1.c` to `p11.c`, `v1.c`, `v2.c`: one-line functions of members,
  pointers, indexing, `&`, compound assignment, `++`/`--`, the comma and
  volatile forms. Run each with
  `build/compiler test-tape-stream -w --refusals FILE`. `p4.c`, `p8.c` to
  `p11.c` need one unit per function (a bail sends a whole unit to the full
  pipeline): `python3 scripts/split.py FILE OUTDIR`, then run on `OUTDIR/*.c`.
- `scripts/show.sh`: a compact view of `--lowered` / `--print NAME` dumps
  (`build/compiler test-tape-stream -w --print NAME F.c 2>&1 | sh show.sh`).
- `scripts/gen.py`, `gen2.py`: slice 1's generators of one-function units
  (`gen.py SEED COUNT DIR`); slice 2 still has to extend them with places.

With the branch's head on 2026-12-06 (Develop build, the session's
container) every taken function of every probe equals the lowering's stream
(0 different, 0 invalid). The comma probes `p10.c`/`p11.c` are mostly
refused by "a comma whose value is a constant", which is wider than it
should be (see the pull request's open items).
