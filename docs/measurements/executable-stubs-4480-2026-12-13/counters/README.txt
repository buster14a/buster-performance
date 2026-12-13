perf stat on the 9700X, user mode, under the lock, pinned to CPU 2.

benchmark-executable --only references, the whole run (all 73 rows), two runs each:
  m0  1,126.7 M instructions  435.7 M cycles   80,333 branch misses   82.96 M taken branches
  v2  1,097.5 M               443.6 M          84,335                 79.70 M
  m0  1,128.6 M               437.2 M          90,334                 83.44 M
  v2  1,097.4 M               446.2 M          85,327                 79.68 M
  m0  440.7 M cycles  4.31 M ls_bad_status2.stli_other  50.9 M ex_no_retire.load_not_complete  108.8 M ex_no_retire.not_complete  451.7 M ex_ret_ucode_ops
  v2  442.7 M         3.74 M                            50.9 M                                 112.6 M                             453.6 M
  m0  433.9 M         4.18 M                            48.8 M                                 105.0 M                             453.5 M
  v2  442.3 M         3.63 M                            51.4 M                                 112.4 M                             451.3 M

The plain row alone (patches/prof.patch, BUSTER_TEST_REFERENCES_ROW=0:0:1:200; pm0 is m0 with it, pv4 v4 with it):
  pm0 1,165.8 M instructions  636.1 M cycles  185.2 M ex_no_retire.not_complete  125.5 M load_not_complete  15.7 M stli_other
  pv4 1,030.7 M               654.6 M         196.6 M                            116.8 M                    7.1 M
  pm0 1,165.8 M               636.9 M         184.8 M                            124.8 M                    15.5 M
  pv4 1,030.7 M               657.6 M         197.9 M                            117.9 M                    7.2 M
and the dispatch stalls (pm0-1.csv, pm0-2.csv, pv4-1.csv, pv4-2.csv): load queue full 234.1 M cycles by pm0 and 313.0 M
by pv4; AG tokens 14.8 M and 0.9 M; backend-stalled slots 2,618 M and 3,019 M; frontend-starved slots 77.9 M and 27.1 M.
