# Folded NaNs and INT64_MIN (buster #6266, #6216; pull request #6347)

`wf_bench --sweep` of head `503a69b8c` against its merge base `717997137` on the Ryzen 7 9700X, for `buster-wf-cc` and for
`buster-wf-opt -O2`, on `sqlite3` and `shell`. Both are within the 1% gate; the slowest placements read 1.0041 and 1.0030.
Each folder has the table, the sweep's manifest and its raw samples. Later commits of the pull request change tests and docs only.
