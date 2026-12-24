# Empty case range is no duplicate (buster#6296), 2026-12-24

9700X sweeps (`wf_bench --sweep`, sqlite3 and shell, eight placements) of buster head `959cf18ed`
over its base `b240baccc`. `sweep-6296` is `buster-wf-cc`, `sweep-6296-opt` is `buster-wf-opt -O2`.
Each holds the raw results, the manifest and the report's table. Both are within the 1% gate.
