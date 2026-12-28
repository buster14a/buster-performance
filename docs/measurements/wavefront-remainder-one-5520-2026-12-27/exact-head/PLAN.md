# Plan, written before timing (2026-12-28)

Base `703deb72c`. Computed goto `f226b1e70` (buster#6609), remainder `64bedf7b9` (buster#6611). Each differs from the base in the objects
listed in `changed`, so only the programs linked from them are timed; the others would be the same bytes.

- **Limits** (buster#5520): 25 interleaved pairs at placements 0, 3 and 6. radbin at most 1.01, each Lua script at most 1.02. The other five
  standard placements are timed too and reported.
- **Is the slower code at some placements chance?** 48 placements, each a random order of Lua's 33 objects behind a pad of a random multiple
  of 16 bytes below 4096 (`random.seed(6534)`), the same for base and head, 7 interleaved pairs each. For each script and arm, a placement is slow when its median is over
  1.03 times that arm's median over the placements. **Chance** if head has no more slow placements than base by more than sampling explains
  (exact two-sided sign test on the placements slow in one arm only, over all five scripts, p < 0.05); **the change's cost** otherwise.
  The change's worth is the mean over placements of the ratio of the five scripts' summed medians, with its standard error.
- **radbin** decides the remainder: all eight placements. radlink runs none of the removed divides on this input and is a control at 0, 3 and 6.
