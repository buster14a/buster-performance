# Timing floating compare load selection

Two 9700X sweeps of SQLite and Lua used eight interleaved rounds for three variants at both generated targets. All 576 timed processes succeeded. The SQLite verification hashes and five independent Lua outputs matched for each candidate and target. The common reference was main at `eb2ca3222`. Each table uses the median of within-round percentage changes.

In the first sweep, PR 3645 and a rule that kept an earlier independent operand loaded both slowed Zen 5 Lua arithmetic in all eight pairs, by 1.80% and 1.66% respectively. The latter also slowed speedtest1 by 0.90% and Lua tables by 2.00%. The five-script total changed by +0.20% on Zen 5 and −0.29% on x86-64. This variant is excluded.

In the second sweep the compare could fold only the immediately preceding load. Zen 5 Lua arithmetic still used 1.55% more cycles in every pair, even though the five-script sum used 0.20% fewer and speedtest1 used 0.03% fewer. The arithmetic-only control disabled compare folding but kept the PR’s arithmetic, packed and conversion forms. It recovered the ordinary Znver5 arithmetic timing (−0.29%) but added 0.75% to x86-64 speedtest1 and 0.60% to its Lua total. It also lacks the compare form requested by the issue. The branch-only diagnostic restored none of the Lua object files that differed from the reference. None of these trials changes the submitted default.

The archive includes the program outputs, object identities, source experiments and timed rows. After extraction, `python3 summarize.py ready ready.tsv` or `python3 summarize.py adjacent adjacent.tsv` regenerates the tables.
