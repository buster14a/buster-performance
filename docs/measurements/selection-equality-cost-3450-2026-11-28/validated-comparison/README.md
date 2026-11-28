# Check floating equality recurrence after validating the select operands

The source in #3712 at `d4bd3040eaa13c4f8dccdf43d2c735333fe2778e` reuses the BURS classification for direct and uniquely linked adjacent-copy conditions. The independent selection path checks the operand walk itself. The Release measurement compiler uses the same source with the textual-IR benchmark instrumentation in the parent directory.

All five actual equality-select fixture sizes took fewer cycles in each comparison. The paired reductions ranged from 6.34–6.72% at one equality to 43.22–43.70% at 256 equalities. The loop-carried IR used 1.665% fewer instructions in both outer pairs. Its cycles changed −2.404% and −0.036%. Across the 32 Lua functions, cycles changed +0.305% and −0.684% and instructions +0.016% in both. The 5,957 full selection plans retain digest d15b788da26467e5 and all 1,530,055 production selector checks passed in the Debug build.
