# Trial 4 and its matched private scanner

**Trial 4 is the selected link layout.** Qualification is in progress. The reference set includes the newly matched `t4p`, frozen `paired`, the original drivers, both Embed pad policies and frozen `packed`. [The first clean replay](REPRODUCTION.md) confirmed the startup loss. [The earlier layout trials](LAYOUTS.md) and [the review](REVIEW.md) explain the selection. The data in a screen cannot qualify a build.

[One source patch](build/lexer.patch) · [Block profiles](build/lean-profiles) · [Private optimizer profile](build/paired-profile) · [Final orders and linker scripts](build/release) · [Release Makefile](build/release.mk) · [Replay](REPLAY.md)

The [standalone token check](token/README.md) detected the same wrong answer even when both modes agreed. [All 50 clean observations and 44 unaffected controls passed](token/summary.tsv). G1 and G2 on [#5715](https://github.com/buster14a/buster/issues/5715) remain pending. No production Step 2, shared walks, merges or changes to #6915.

[Startup ratios and intervals](tables/tiny-cells.tsv) · [Unrounded fault decisions](tables/startup.tsv) · [Raw samples](small/runs) · [Separate child probes](tables/screen.tsv)

---
Agent session: 6b37965b-b60c-83eb-a08a-69fae63b607b (Codex thread ID, no share URL is exposed)
Model: OpenAI / GPT-6

Agent session: [private session](https://app.t3.codes/threads/b3daff85-79c6-4426-92d5-e5f035648cec/mcp%3Ae3d43258-001e-41db-8e2f-f64397e78ad6)
Model: Google Antigravity / gemini-4-neon (thought_level=xhigh)
