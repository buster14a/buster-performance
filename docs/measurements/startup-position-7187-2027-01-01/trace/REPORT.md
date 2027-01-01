# Which child pays for entering execve?

**The first child pays once for the launcher's copy of glibc's `execve` entry page.** All 216 first children faulted there. None of the 5,256 others did. Inverting the order put the charge on a filler even when `00162.c` ran second. Every target kept exactly the same ordered compiler-image faults as the other targets at its pad.

[Child counts](tables/reconciliation.tsv) · [Pre-exec sites](tables/preexec-sites.tsv) · [Raw event text](streams) · [Host and runtime](host_info/env.txt) · [Untraced test](../tables/touch-effects.tsv)

## The instruction and the task charged

1. The [pinned launcher](disasm/fault-child.disasm.txt#L1538) starts one process per source with `posix_spawn` at PIE offset `0x26ca`. It calls [`wait4`](disasm/fault-child.disasm.txt#L1572) at `0x275c`. These calls are lines 683 and 693 of the reconstructed `fault-child.c`. A child's counter starts before the compiler takes over.
2. On this host the [glibc spawn path](disasm/libc.disasm.spawni.txt#L127-L151) sets `CLONE_VM | CLONE_VFORK | CLONE_CLEAR_SIGHAND` with exit signal `SIGCHLD`. `0x104282` calls `0x120700`. The [wrapper](disasm/libc.disasm.clone.txt#L45-L53) loads syscall number `0x1b3` (435, `clone3`). The child runs the setup code in the parent's address space, with the parent suspended. The child has its own Linux task accounting. The nearby exported `__clone` symbol in objdump labels is not the call target. See the [matching glibc source](https://github.com/bminor/glibc/blob/1848099f063e99d4ffecbd7667766d54862398b9/sysdeps/unix/sysv/linux/spawni.c#L387-L430).
3. **Every child** pushes a return address with `call rdx` at libc `+0x12072a`. The address is eight bytes below the top of a fresh 0x9000-byte anonymous mapping, every time. The [36 KiB allocation](https://github.com/bminor/glibc/blob/1848099f063e99d4ffecbd7667766d54862398b9/sysdeps/unix/sysv/linux/spawni.c#L342-L364) rounds 32 KiB plus 512 bytes and argument-pointer space up to a page. glibc unmaps it after each spawn. The virtual address can be reused.
4. **Only the first child** faults a second time before exec. The parent [loads the address](disasm/libc.disasm.spawni.txt#L706) of `execve`. The child [calls through that pointer](disasm/libc.disasm.spawni.txt#L464) after the file actions. Both the fault address and the instruction pointer resolve to [`execve+0`, the `endbr64` at libc file offset 0xe6e00](disasm/libc.disasm.execve.txt#L46-L48). The actual system call follows at `0xe6e09`. This is a fetch on page `0xe6000` of the old address space. The parent has no recorded earlier libc fault in the aligned 64 KiB region containing that entry in [any of the 216 runs](records/launcher-libc-windows.tsv). The addresses and symbols here apply to the measured libc build. These bins describe addresses. The machine's fault-around setting was unreadable.
5. The first child's fault makes that page accessible through the shared mapping. A successful exec gives the child a new address space. The launcher keeps its old one, so subsequent spawns can enter the wrapper without incurring that fault. The [parent-read experiment](../touch/PLAN.md) tests this explanation directly without perf. It changes no compiler bytes.

For example, the [first triplet](records/target-events-p0-w01.tsv#L2-L4) has two events before the first `wf_cc_start` fetch. The second matches `execve` in both address columns. The [matching maps](records/target-mmaps-p0.tsv#L10-L19) supply the mapping starts, offsets and permissions. Subtract the start of the executable libc mapping and add its file offset to recover the two instruction offsets above. [All pre-exec rows at pad 0](records/preexec-p0.tsv) show both events on the first input and the stack write alone thereafter.

## Every term in wait4

Each pad has 24 matched F/B/L triplets, with `00162.c` first, second or at its original later position. Each triplet used one physical t7s copy. Within each pad all six orders crossed all four copy indices once. Four waves per pad gave [12 locked measurements](holds) on CPU 2. A separate setup pilot and two static inspections are outside the 216 list invocations. The 216 traces reported no lost samples or events.

| Per target launch | First | Second | Later |
|---|---:|---:|---:|
| Spawn stack, before exec | 1 | 1 | 1 |
| glibc execve entry, before exec | 1 | 0 | 0 |
| Argument page, included in wait4 only | 1 | 1 | 1 |
| t7s text, pad 0 / high pads | 14 / 13 | 14 / 13 | 14 / 13 |
| t7s read-only including ELF header | 4 | 4 | 4 |
| t7s BSS | 59 | 59 | 59 |
| Variable stack, after exec | 0–2 | 0–2 | 0–2 |
| **Total at pad 0** | **80–82** | **79–81** | **79–81** |
| **Total at 3168 or 3696** | **79–81** | **78–80** | **78–80** |

[Fixed sites](tables/fixed-sites.tsv) include one kernel-mode access at `0xe00000` in BSS. The fault address determines the mapping. A kernel instruction pointer alone does not classify the charge. The [variable sites](tables/variable-sites.tsv) lie in the process stack and include kernel writes and user accesses by the compiler. Page crossings vary across launches with ASLR enabled. The observed stack means differ between the lists, so a difference of two individual totals need not be exactly one. [Per-pad splits](tables/summary.tsv) and [round contrasts](tables/contrasts.tsv) retain that variation. Round-level sign tests are descriptive because rounds share holds and copies. The [untraced estimates](../tables/effects.tsv) use separate blocks.

## Why perf counts one fewer than wait4

In every one of the 5,472 children, `wait4` reported one more minor fault than the period-one perf record. This constant is separate from the first-position effect. The [Linux 6.18.50 source](https://github.com/gregkh/linux/tree/7cfc41f8e80f11ffa8382ed1a505154ceffb79c7) predicts the discrepancy.

* [The initial argument stack](https://github.com/gregkh/linux/blob/7cfc41f8e80f11ffa8382ed1a505154ceffb79c7/mm/vma_exec.c#L107-L151) starts one pointer below a page boundary. [Copying the filename, environment and arguments](https://github.com/gregkh/linux/blob/7cfc41f8e80f11ffa8382ed1a505154ceffb79c7/fs/exec.c#L1835-L1846) calls [`get_arg_page`](https://github.com/gregkh/linux/blob/7cfc41f8e80f11ffa8382ed1a505154ceffb79c7/fs/exec.c#L144-L175) on the new address space. All 332 string bytes fit in a single page.
* [The kernel faults that page in without register state](https://github.com/gregkh/linux/blob/7cfc41f8e80f11ffa8382ed1a505154ceffb79c7/mm/gup.c#L1126). [`mm_account_fault`](https://github.com/gregkh/linux/blob/7cfc41f8e80f11ffa8382ed1a505154ceffb79c7/mm/memory.c#L6405-L6424) increments the task counter and returns before emitting the perf event when `regs` is null.
* A [separate post-trace boundary test](../tables/gap.tsv) used the pinned singleton launcher and pad-0 t7s. It varied only the padding length with the number of pointers fixed. The predicted gap was the ceiling of (string bytes + 8) / 4096. It stepped from one to two at **4,088 → 4,089 bytes** and from two to three at **8,184 → 8,185**. All 28 observations matched, including the original footprint and the two larger whole-page shifts. Both pre-exec faults and all 77 fixed faults remained present. This supports the kernel explanation without attributing a sampled IP to an unsampled event.

The initial eight-byte displacement applies to this kernel and pointer width. The diagnostic used one copy, one pad and one hold and was not precommitted.

[Replay instructions](../REPLAY.md) cover the raw streams, symbol maps, holds and exclusions. Gemini 4 Neon at xhigh collected the traces and wrote the extractor and first analysis. The integrated replay also checks the mapping and child joins for every wave.

---
Agent session: 6b382279-9e9c-83eb-b889-15293a283061 (Codex thread ID, no private share URL exposed)<br>
Model: OpenAI / GPT-6

Agent session: mcp:196ce2b5-61cf-4a25-8bb8-2cbfd5e0c176 (T3 thread ID, private URL withheld)<br>
Model: Google Antigravity / gemini-4-neon (thought_level=xhigh)
