# Checking promotion input order and dominance together

The optimized path checks the local order and dominance of operands with the dominator tree that SSA promotion already builds. Failure and unreachable-block paths retain the original diagnostic precedence. The native comparison is against the operand-type-window implementation in PR 3723. The measurement patch includes both production changes and applies to the original measurement baseline a65eb9019. PR 3727 adds the diagnostic and rollback fixtures. Its 2,952 SSA checks, 148,606 IR checks and 384,684 optimizer checks all passed, including both frozen SSA digests.

On the Ryzen 7 9700X, CPU 2, the locked runner interleaved ten pairs for each full Tier 1 compile. The SQLite and Lua VM objects matched their frozen hashes in all separate verification and profiling runs.

| Input | Metric | Median paired change | Pairs lower |
| --- | --- | ---: | ---: |
| lua | wall | -0.3799% | 7/10 |
| lua | cycles | -0.5035% | 10/10 |
| lua | instructions | -0.8437% | 10/10 |
| sqlite | wall | -1.4088% | 6/10 |
| sqlite | cycles | -0.8877% | 10/10 |
| sqlite | instructions | -1.3390% | 10/10 |

Each profiling round consists of three SQLite compiles or ten Lua VM compiles. The six functions named in issue 1379 accounted for the following percentages of user-cycle samples.

| Input | Build | Round 1 | Round 2 |
| --- | --- | ---: | ---: |
| sqlite | base | 5.945% | 6.255% |
| sqlite | head | 6.358% | 6.450% |
| lua | base | 3.907% | 3.902% |
| lua | head | 3.703% | 4.022% |

Run `python3 summarize.py receipts` to reproduce the timing summary. The eight perf reports and eight corresponding object hashes are in profiles.tar.gz. profile-shares.tsv also reports the row verifier alone and the expanded eight-symbol sum.
