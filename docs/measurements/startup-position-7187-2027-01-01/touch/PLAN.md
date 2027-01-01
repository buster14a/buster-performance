# Read the execve entry in the parent

Supplement to the [frozen study](../PLAN.md), specified after inspecting Neon's pilot. The pilot showed a pre-exec instruction fault at libc offset 0xe6e00, the entry to execve, for the first child. A fresh spawn stack was touched at every position. A test of this explanation should move the first charge to the parent while leaving later children alone.

Use one disposable copy of the launcher source. Both arms are hard links to the same executable. Before the loop, read one volatile byte at the resolved address of execve (prime) or posix_spawn_file_actions_addopen (control, already called). Record RUSAGE_SELF immediately before and after the read. The two names have the same length. No extra process, warm-up compile, tracing, Buster change, or change to the child's arguments, environment or stack padding. This tests where a fault is charged. It is not a proposed launcher modification.

Run 12 separate untraced holds T000–T011 after completion of the primary run. Each uses all three pads and the same matched triplets and four-copy rotation as P000–P029. For every list use both arms back to back with the same physical executable. Run prime first when the sum of the integer block index divided by six (rounded down), round and pad index is odd. All indices start at zero. There are 28 visits per list per block and pad, 12,768 children per block. Keep all blocks, with no extensions or replacements.

Report the change in the parent's count around the load. Compare the target's **control minus prime** mean at F, B and L and the first-minus-second difference before and after the read. Use the 12 paired block means for pointwise 95% Student intervals. Also score child number one regardless of source. The prediction is +1 for the parent read under prime, −1 for the first child, no change on later children. Use the pinned experiment, separately, to assess whether the diagnostic control shows the same first-launch effect.

---
Agent session: 6b382279-9e9c-83eb-b889-15293a283061 (Codex thread ID, no private share URL exposed)  
Model: OpenAI / GPT-6

## Schedule correction before T000

The [initial schedule](https://github.com/buster14a/buster-performance/commit/c3344cfc5ec3954f2f941d0deebe67c75796076a) used block + round + pad index + order slot. Enumerating it before acquisition exposed a correlation with list order. At pad 0 prime would go first in 280 F pairs, 168 B and 56 L out of 336 each. The corrected schedule gives 14 of 28 at every position in each block. Block b + 6 visits the same orders as b with the opposite read first. Each order and position is thus balanced across blocks. No T block used the initial schedule. The [original study](../PLAN.md) is unchanged.
