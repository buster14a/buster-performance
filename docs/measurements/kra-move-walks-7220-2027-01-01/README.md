# K-RA's walks when it places moves over calls (buster#7220)

Head `3fc9c810c38e19e3c5be10ff3ede60f6f85d9127` over `0552739f6031631d2e74edf5fc4a97e222fe7930`, on the Ryzen 7 9700X, after the review cleared this head.

- **Compile time,** `opt/`: `wf_bench --sweep` for `buster-opt -O2`, `550c372cb84a0d6d`, the default profile (`sqlite3`, `shell`), since the
  change is local to the register allocator. Means 1.0010 and 1.0002, slowest placement 1.0048. **Within the 1% gate.**
- **What `buster-opt` generates,** `runtime/`: speedtest1, Lua and radbin compile to the same objects, 74 of 74, so nothing is timed. The drivers
  are the sweep's at place `p0`. `speedtest1.c` is sqlite's at `ccc132c5be20ab5c755c97a08d06b1b592fef330`.
- **What the change is for,** in a cloud container: a file of 16,000 small functions and one that calls them all takes 352 ms instead of 611
  ([how it was found](../zev-comparison-2027-01-01/README.md)).

---
Agent session: [private session](https://claude.ai/code/session_01TiDLnsx7g7Kf6Pg1a2Ye7Q)
Model: Anthropic / claude-opus-5-6
