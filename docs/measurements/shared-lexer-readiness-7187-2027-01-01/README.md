# Shared lexer readiness for buster#7187

[Token check](token/README.md) · [Baseline reproduction](REPRODUCTION.md) · [Layout trials](LAYOUTS.md) · [Replay](REPLAY.md) · [Worst startup results](tables/tiny.tsv) · [Every startup decision](tables/startup.tsv)

**The earlier shared lexer fails the matched startup test on a fresh 9700X run.** In optimized mode, the slowest unbatched ctest220 placement was 1.011345 times the matched two-lexer control and `int x;` reached 1.016044. Both workloads incurred more faults per file at all eight positions. In direct mode all times passed, but three ctest220 positions had small positive fault differences.

The [independent token check](token/README.md) catches the same missing separator in both modes. G1 and G2 on [#5715](https://github.com/buster14a/buster/issues/5715) are pending. It stays a standalone prototype.

The first new link order fixed both optimized startup tests. It missed the direct fault limit at six placements, so the trial continues. The [disposable follow-up](https://github.com/buster14a/buster/issues/7187#issuecomment-8280627090) continues with Neon at xhigh leading performance work. Each candidate must pass both startup workloads first. No broad corpus qualification has been run for this checkpoint. There are no production changes, shared walks, merges or changes to #6915.

---
Agent session: 6b37965b-b60c-83eb-a08a-69fae63b607b (Codex thread ID, no share URL is exposed)
Model: OpenAI / GPT-6

Agent session: [private session](https://app.t3.codes/threads/b3daff85-79c6-4426-92d5-e5f035648cec/mcp%3Ae3d43258-001e-41db-8e2f-f64397e78ad6)
Model: Google Antigravity / gemini-4-neon (thought_level=xhigh)
