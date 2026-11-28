# Lua floating memory folds at matched dispatcher addresses

The normal-layout comparison on the PR head 9d6fa411b7 showed 6.75% more cycles on Lua arithmetic at znver5. The current sweep relinks the same frozen program objects so each pair has the same luaV_execute address modulo 64. Every linked program passed all five Lua output checks. Eight interleaved rounds at each of four dispatcher addresses, two targets and five workloads produced 640 timed outputs.

For arithmetic at znver5 the paired median changes were +0.76%, −0.05%, −3.32% and +0.13% at residues 0, 16, 32 and 48. For the sum of five Lua scripts these were −0.06%, +0.78%, −0.49% and +0.13%. At x86-64 the five-script total moved −0.06%, −2.42%, +0.54% and −0.03%. The 6.75% slowdown from the normal link did not reproduce with matched VM entry alignment. Placement can still change the sign for individual workloads. The raw process receipts and actual VM and main symbol addresses accompany the complete table.
