# SQLite traffic with the same starting database state

The original placement sweep reused its database between runs. For this control, all four zero-padding runs used the same executable path, identical arguments, and fresh databases. The execution order was parent, candidate, candidate, parent. All four SQLite outputs matched the frozen mix1 hash and all four Callgrind traces had zero unmatched instructions.

Each parent run executed 53,776,250 edge reloads and each candidate run executed 51,822,105, a reduction of 1,954,145. The other six allocator traffic counts matched exactly in all four runs. counts.tsv gives the absolute counts. receipts.tar.xz contains all four native profiles, the verification outputs and the measured totals.
