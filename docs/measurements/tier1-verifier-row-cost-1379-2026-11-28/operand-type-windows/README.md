# Reusing the operand-type windows in the IR verifier

The candidate reuses the first 128 instruction types while they cover the current batch. Later batches always have two complete 64-byte windows. The patch applies to a65eb9019. Both Release builds compiled the SQLite amalgamation and Lua lvm.c on CPU 2 of the Ryzen 7 9700X under the project lock. Both output objects matched their frozen SHA-256 digests.

In ten alternating pairs, SQLite user cycles fell 0.318% and instructions fell 0.039%. The candidate used fewer cycles in nine pairs. Lua user cycles fell 0.281% and instructions fell 0.021%. The candidate used fewer cycles in six pairs. Paired median wall time changed −0.797% for SQLite and +0.084% for Lua.

Guard-page fixtures now cover 63–65, 127–129 and 143–145 rows. The unchanged verifier and the candidate produced identical verdict and use-list digests on the expanded corpus. Updating the two frozen constants to the values independently obtained from the baseline gave 148,606 successful IR checks and 384,684 successful optimizer checks.

The two matched profiles per build put the original six verifier symbols at 6.16–6.28% of SQLite compile cycles on the parent and 6.03–6.07% on the candidate. For Lua the intervals were 3.18–3.98% and 3.94–4.27%. The row verifier itself used 2.50–2.61% of SQLite cycles and 1.56–1.73% of Lua cycles on the candidate. Sampling variation is visible in the aggregate Lua shares. See profile-shares.tsv and the eight source reports.
