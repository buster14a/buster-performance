# The SQLite dispatch latch

The #3631 compiler emits a reload from offset 0xd8 in the live dispatch frame 5,838,938 times. This experiment restricts the allowed register set for its one value in the captured 3,591-block, 8,108-value `sqlite3VdbeExec` function. The diagnostic is measurement-only. The production candidate and its control both use the normal allocator. Here the control is the #3631 compiler. The cloud runs use the frozen native headers and source inputs and Callgrind, with the exact code and tag control checked before comparison. The native four-layout qualification of #3631 itself is in the sibling directory.

Restricting the value to R12 increased executed image instructions by 8,092,009. Restricting it to R15 increased them by 3,056,287. The hot reload still executed 5,838,938 times in each image. R15 changed its destination register. All three outputs matched SQLite's verification hash. Neither restriction is suitable for a compiler change.
