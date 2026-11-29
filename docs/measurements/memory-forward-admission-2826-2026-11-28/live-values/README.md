# Same-block forwarding of values already live at the load

This variant reuses the value from an earlier store or load of the same address in the same block. It requires a constant or a value with an independent later use in the block. An intervening store or memory barrier invalidates earlier candidates. It was compared with the default Tier 1 pipeline on the Ryzen 7 9700X, CPU 2. The memory pass was explicitly enabled for the candidate. The 34 translation units comprise SQLite speedtest1 and Lua 5.4.8. Only speedtest1 and Lua’s string library changed object code in the controlled build.

The ordinary driver run (five timed executions and three compiles) used 0.68% fewer generated-program user cycles on speedtest1 and 0.32% fewer on the five Lua scripts. Compilation used 0.24% more cycles for SQLite and 0.37% more for Lua.

The four-placement repeat comprised 384 successful timed executions, eight paired rounds for two builds and six workloads at each placement. Separate validation checked the SQLite verification hash and all five Lua outputs on all eight linked configurations. SQLite used 0.44%, 0.13%, 0.16% and 0.78% more cycles at the four placements. Lua’s five-script paired sum changed by −0.10%, +1.34%, +0.27% and −0.08%. This policy misses issue #2826’s acceptance criterion. The default memory pass remains off.

The summary uses within-round paired percentage changes. To reproduce it, extract raw.tar.gz and run `python3 summarize.py timings 2826`. The archive contains the measured patch. The executable hashes, entry addresses and oracle outputs are in verification.tsv.
