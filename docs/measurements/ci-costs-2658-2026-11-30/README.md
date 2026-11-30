# Shard costs after the pooled in-process compiles (buster#2658, 30 November 2026)

The cost tables recollected from all 60 suite logs of the first three passing merge candidates with
[buster#3765](https://github.com/buster14a/buster/pull/3765), whose driver test shares arenas between its in-process
compiles and whose direct path comparison runs in workers:

- [46336941182](https://github.com/buster14a/buster/actions/runs/46336941182): #3765's own candidate. Its test matrix
  ended 1,243 s in; the build workflow it touched ran to 1,749 s.
- [46336942997](https://github.com/buster14a/buster/actions/runs/46336942997): 21.9 min end to end.
- [46339686081](https://github.com/buster14a/buster/actions/runs/46339686081): 21.3 min end to end.

The 45 passing candidates of 29 November took a median of 30.4 min (range 25.4–34.4).

`bash tools/ci/costs.sh LOGS 46336941182 46336942997 46339686081` (buster main at c4c3ce2d) wrote the tables. `plans/`
times the deal by the 29 November tables (`ROW-old-deal.txt`, `costs plan --deal`) and the new tables' deal
(`ROW-new-deal.txt`), both by the new costs, in seconds of the slowest CPU these rows drew, an EPYC 9V74:

| Row | Old deal | New deal |
| --- | ---: | ---: |
| vector plain | 240.0 | 237.0 |
| vector ASan | 620.9 | 548.4 |
| vector TSan | 909.2 | 847.3 |
| vector MSan | 726.8 | 655.3 |
| native plain | 389.9 | 379.6 |

The commands #3765 changed, summed over their parts. The old costs are in seconds of an 8573C, the new in seconds of a
9V74 (0.93 of an 8573C's):

| Row | Driver parts, old | Driver parts, new | Direct path comparison, old | Direct path comparison, new |
| --- | ---: | ---: | ---: | ---: |
| TSan | 4,448 | 2,321 | 1,032 | 143 |
| MSan | 3,435 | 1,959 | 836 | 105 |
| ASan | 2,336 | 1,737 | 1,376 | 79 |

Files: `jobs-RUN.txt`, the jobs `costs.sh` read; `logs.tar.gz` and `logs.sha256`, the 60 logs; `plans/`.
