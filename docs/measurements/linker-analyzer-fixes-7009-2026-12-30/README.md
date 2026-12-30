# Linker static analyzer fixes (#7009 Step 1)

9700X post-review `wf_bench --linker` qualification for [buster#7145](https://github.com/buster14a/buster/pull/7145)
(head `670c94a2eb50d66e3240ee147c45612eda0155c7` vs base `5314f69e880d337dabe4587f6babb21209ba233b`):

- **Whole links:** all 20 rows within limits (14 within 1%, 6 noisy within 2%).
- **Relinks:** all 15 rows within limits (3 within 1%, 12 noisy within 2%).
- **Noisy rows together:** within 1%, geometric mean 0.9991 [0.9952, 1.0028].
