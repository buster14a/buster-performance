# Plan, written before timing (2026-12-28)

Base: main at `7ea5acc44`. Head: `2e287ab2c`, computed gotos that read their address from the table in the jump (buster#6534, second step).
Of the six programs only `lua_lvm.o` changes, so only Lua is timed.

- **Limits** (buster#5520): 25 interleaved pairs at placements 0, 3 and 6, each script at most 1.02. The other five are timed too.
- **Worth:** the 48 random placements of buster#6609's plan, the same for both sides, 7 pairs each: the mean ratio of the five scripts' summed medians with its
  standard error, and the slow placements by that plan's rule.
- **Decision:** propose it if the limits and the 1% cold-compile gate hold and the mean ratio is below 1 by more than two standard errors. Otherwise record it
  and leave main as it is.
