# Which object should Step 2 produce at `-O0`?

For [buster#7187](https://github.com/buster14a/buster/issues/7187), **choose the driver from the target options and choose the four macro values from the last PIC or PIE option**. Treat these as independent decisions. Passing the original line to either old driver loses cases. [The matrix](matrix.tsv) gives the input, reference command or explicit outcome, macro values and whole-object SHA-256 for each case.

This is an offline design test. No Step 2 implementation was tested. Nothing here changes a compiler, a gate, search policy, performance requirement or hold.

## Reference rules

Freeze both binaries at the [revision used by the design](https://github.com/buster14a/buster/tree/1c55876969719d3eedacc71ac22f4bda737e7f53). Use the same input file, language settings and user arguments for candidate and reference. Only the reference undergoes the following rewrite.

| Candidate at `-O0` | No target option | One or more `-march=` or other `-m` options |
|---|---|---|
| No relocation option, or any of the four negative forms last | `buster-cc -O0` | `buster-opt -O0` |
| Last is `-fpie` or `-fPIE`, 0–249 user definitions | Same `cc` plus four leading definitions | Same `opt` plus four leading definitions |
| Last is PIE, 250–253 user definitions | Accept, check explicit output | Accept, check explicit output including target |
| Last is `-fpic` or `-fPIC` | Refuse PIC, exit 1, no object | Refuse PIC, exit 1, no object |

1. Consume option operands before classifying. For example, `-I -fPIC` names a directory. Even an explicit baseline, a disabled feature or an ignored `-m64` selects the optimizer driver. Keep all target options and their order. Unsupported target options still have to fail.
2. Remove **all eight spellings** of the relocation family. The final spelling decides the initial state. No flag, `-fno-pic`, `-fno-PIC`, `-fno-pie` and `-fno-PIE` all leave the four names absent. Thus `-fPIC -fno-pie` gives an ordinary object. `-fPIE -fno-pic` clears PIE too.
3. For PIE, prepend `-D__PIC__=N -D__pic__=N -D__PIE__=N -D__pie__=N`, with `N=1` for `-fpie` and `N=2` for `-fPIE`. Preserve every user `-D` and `-U` in order, even those before the last relocation option. An off switch suppresses the built-ins without erasing a user definition.
4. Final PIC has a **refusal** oracle. The separate Clang macro check still expects `11..` or `22..`. Never turn PIC into a passing object test by synthesizing two defines.

The four characters always mean `__PIC__ __pic__ __PIE__ __pie__`, in that order. A dot means absent, `0` means defined to zero. For example, `-O0 -D__PIE__=7 -march=x86-64-v3 -fpie -U__pic__` needs `1.71`. Its byte reference is

```sh
buster-opt -O0 -D__PIC__=1 -D__pic__=1 -D__PIE__=1 -D__pie__=1 \
    -D__PIE__=7 -march=x86-64-v3 -U__pic__ -w -c object.c -o out.o
```

## Where four extra definitions stop fitting

The design pin reserves three of 256 slots. At 249 definitions the synthetic line just fits. At 250 the ordinary synthetic line fails on definition 250. A refusal here would test the reference's argument budget. The candidate must still compile the unmodified command. Use the same explicit output policy for all four counts, including when an early `-U` happens to free a slot.

| User `-D` count | Last numbered definition | `-fpie` | `-fPIE` | One definition is `-D__PIE__=7`, with `-fpie -U__pic__` |
|---|---|---|---|---|
| 250 | 1250 | 1111 | 2222 | 1.71 and D249 = 1249 |
| 251 | 1251 | 1111 | 2222 | 1.71 and D250 = 1250 |
| 252 | 1252 | 1111 | 2222 | 1.71 and D251 = 1251 |
| 253 | 1253 | 1111 | 2222 | 1.71 and D252 = 1252 |

In the matrix `@N` expands in place to N separate arguments, `-DBUSTER_D1=1001` through `-DBUSTER_DN=1000+N` (decimal sums). The probe checks **every** numbered value and absence through D255 after the last one. The override column uses N−1 numbered definitions. At 250, both `-fPIE -U__PIE__ @250` and `-fPIE @250 -U__PIE__` expect `22.2`. Only the former fits if the four synthetic definitions are added. Plain and cancelled PIE/PIC still use bytes through 253.

**The limit is revision-dependent.** [The C dialect change](https://github.com/buster14a/buster/commit/3fb216ac298153e1469e522b064cc39c91980ad9) reduced the reservation to two before the [#7232 snapshot](https://github.com/buster14a/buster/tree/886c9a1408d7c34f16e556ddbc3d32ce63b24ddb). The two drivers accepted 253 and refused 254 at the [design pin](limits253.tsv), then accepted 254 and refused 255 at the [later pin](limits254.tsv). A newer freeze can fit 250+4. It must preserve that revision's 254-user capacity, including a corresponding explicit PIE case if used for Step 2. This record keeps the requested 250–253 cases independent of the four synthetic slots.

## Evidence

[Replay instructions](REPLAY.md) cover the standalone C checker, the frozen builds and future candidates. The 851 portable rows comprise **84 cc objects, 559 opt objects, 42 explicit outputs and 166 PIC refusals**.

- Nine target profiles each cover no relocation option, eight single options and all 64 ordered pairs. Additional cases exercise longer chains, all 34 feature switches in both directions, repeated options, joined and separate operands, user precedence, the limit and cancellation. [Five native cases](native.tsv) use a same-host pair separately.
- [object.c](object.c) makes byte differences observable through a shared declaration, relocations, floor, population count and unconditional 32- and 64-byte vector arguments and returns. The frozen v2 object has `roundsd` and `popcnt`. v3 passes the 32-byte value in YMM0 and v4 also passes the 64-byte value in ZMM0. This compile-only fixture does not establish cross-compiler ABI compatibility.
- The second unit records presence and value separately. It checks all [65 varying target macros](targets.txt), the four relocation macros, absence of `__OPTIMIZE__` and `__NO_INLINE__=1`. The five fixed `-march` levels agree with Clang 23.1.4 after the documented `__tune_k8__` exception. Clang starts with `-fno-pic` to cancel its distribution default. [Six feature implications on five extra switch combinations](clang.txt) differ. The exact two answers are checked for each. The frozen optimizer supplies the `-m` reference. Those differences are outside the five-level agreement.
- [23 wrong recipes](wrong.tsv) produce 14 different object hashes, six named refusals, one wrongly accepted PIC object, one target-only difference and one indistinguishable plain object. v4 and znver5 have the same object here but different macros. Plain `-O0` can match in both drivers even on both probes. [The driver identity and sensitivity tests](rejections.tsv) catch the substitution. Neither frozen driver passes as a Step 2 candidate.

The [candidate interface controls](CONTROLS.md) passed with a test double and rejected nine injected faults. The check for a missing definition reads the interior of a 253-definition command. The mode check catches a driver that silently drops PIE only at `-O2`.

## #7232 is a separate mode check

[The search finding](https://github.com/buster14a/buster/issues/7232) used token `7298245:values/read_again_main:0` at `886c9a1408`. [vector](vector.raw) and [v3](v3.raw) both reproduce it. Use the actual host selector and the **original** flags. Do not select the O0 driver by looking at the O2 diagnostic.

| Search command after the host selector | Observed on both tiers | Intended after PIE support |
|---|---|---|
| `buster-cc -O0 -fPIE` | Accept, fresh object | Accept |
| `buster-opt -O2 -fPIE` | Exit 1, no object, `error: -fPIE is incompatible with -O0 fallback emission` | Accept |
| `buster-opt -O2` or `-O2 -fno-pie` | Accept | Accept |
| `buster-opt -O2 -fPIC` | Refuse PIC | Refuse PIC |

[These 40 calls](modes.tsv) include the lowercase case, [the exact mutant](replay.c) and [the unmutated input](valid.c). The mutant passes a `long long *` to a `long *` parameter. Clang 23.1.4 and GCC 14.2 reject that in C17 even with `-w`. It is a driver-mode witness only. The original source has the same Buster split. Neither program is linked or run.

Using cc at both levels makes both accept. Using opt at both levels on this revision makes both refuse. Replacing the O2 PIE option with four definitions also hides the split. Historical reproduction requires the split. The separate future check expects acceptance, a distinct plain control per level and unchanged bytes within each level on these macro-insensitive units. It never uses an O0 object as the O2 reference.
