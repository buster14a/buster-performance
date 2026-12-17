# musl placement investigation (#5310, after PR #5333)

The question: why did #5333's head, at `wf_pad` placement 1040, read 1.2% slower than main on musl's 1,336-unit
batch in two runs? Binaries are main `972214c8` and head `105baf1b`, built as in `../README.md`, with pads 0 to 3584
(`SHA256SUMS`). Every run is on the 9700X under `exclusive.sh`.

1. **Sweep** (`layout.sh`, `layout2.sh`; `sweep_{a,b,c,d}.txt`): 14 placements per build. The medians after itself are
   main 25.075–25.409 ms (mean 25.229) and head 25.157–25.420 ms (mean 25.285), +0.22% mean. p1040 read +0.29% in
   this sweep and +0.37% in `targeted.txt`, against +1.2% to +1.4% before. (`wf_bench --pair` takes at most 8 arms, and
   the first sweep run silently dropped the rest, so they were re-run in `sweep_c` and `sweep_d`.)
2. **Placement the pad doesn't move:** `wf_engine_reset_warm`, 2.5% of musl's cycles, sits in `.text.unlikely.` before
   the pad, so `wf_pad` never moves it. Head's cold growth (+331 bytes) shifts it in every head build. `filler.h` puts a
   331-byte filler at the start of main's `.text.unlikely.` ("basefill"), so main's code gets head's cold layout.
   `fill_{a,b}.txt`: basefill times like main (25.284 vs 25.280 ms at p1040, 25.103 vs 25.118, 25.199 vs 25.244), while
   head stays 0.2–0.7% slower. So it isn't placement.
3. **The code:** `wf_eval_expr` (hot back end, 4096-aligned, not moved by the pad) is 0x10e8 bytes in main and 0x10a5
   in head, with 973 of about 1,050 instructions differing. Only the postfix loop's `.` add-overflow check changes it:
   head without that check compiles `wf_eval_expr` identically to main. `perf3_*`: head has more op-cache misses and
   front-end no-dispatch slots than main at the same layout, while retiring fewer instructions.

The fix (`../hotloop/`) takes the check out of the loop.
