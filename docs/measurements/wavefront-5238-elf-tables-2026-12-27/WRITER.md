# Decisions from the measurements

On the original [44984253b](https://github.com/buster14a/buster/tree/44984253b78fc8c52df1d770e010955903999858)
the [three intervals together](PROFILE.md#the-60-condition) account for 60.71% of cold
mapped ELF emission on raddbg. Only 35.62% belongs to the final name, symbol and Rela
loops. Folding and compaction decide which relocations still need an entry and take
another quarter of the stage. These are shares of **ELF_WRITE**, itself a small part of
a compile. [The experiments](TUNING.md) measure each change separately and together.

## Folding

Of 64,320 initial text relocations on raddbg, 34,966 reach final emission. The initial
pass checks 16 candidates together and keeps unresolved records in order. A scalar loop
previously wrote anywhere from 1 to 16 resolved displacements per nonempty vector. It
had a hard-to-predict exit. The patch still compacts the unresolved records immediately.
It appends patch addresses and displacements to two aligned 128-word arrays. After 112
inputs at most 112 slots can be occupied, so even a full 16-word store fits. The last
group also drains earlier patches when none of its own entries folded. It reads only
the populated prefix and stores in increasing input order, including repeated locations.

## Relocation output

For the common text and data streams, four 64-byte loads supply 16 internal records. A
16-lane unsigned comparison keeps every section tag and invalid index out of the gather.
The gather's merge value removes bit 31 from direct references and is zero for other
out-of-range values. Zero-filled input lanes can read the initialized null entry. Two
groups of eight expand into three 64-byte vectors each. Permutation indices select from
the original records and a vector of remapped symbols and sign words. The resulting
32-bit words for each record in x86-64 ELF order are

```text
offset   0   type   mapped symbol   addend   sign of addend
```

The last partial load uses two 64-bit lanes per input and the last stores use three per
output. No inaccessible pointer is needed to form a zero mask. The extra-section writer
can change destinations and offsets. It and the separate TLS and unwind paths keep their
own rules. Object layout, the mapping and slab protocol, and #5804's short-write logic
are unchanged.

See the linked [cc](code/cc-wf_emit_relas.txt) and [opt](code/opt-wf_emit_relas.txt) loops at pad 0.
Each full group has one `vpgatherdd` and six ordinary unaligned vector stores without a
call. The remap is only 15,652 bytes on raddbg. The baseline IBS samples all hit L1
for those lookups. The [16-load alternative](first-raddbg.txt) saved a few stall slots
relative to gather but was no faster. Output is only promised 8-byte alignment.
The output-prefetch experiments gave no consistent benefit. The stores are cached,
including when a caller will read the resulting object in memory.

## Symbols and strings

The loop still writes local and global entries at their respective positions, records
each remap and appends names in the original order. Source and pool identifier IDs
share a lookup. Bringing both endpoints 24 symbols ahead also brings the length into
use early. For a zero length both addresses are the start. Raw pool strings keep
their existing length rule. The destination space check still includes the trailing
zero and any required mapping growth. An 8–32 byte identifier uses four fixed-width
word copies within its exact extent. Lengths 8–15 repeat both endpoint copies.
Lengths 16–32 cover the first and last 16 bytes, with identical data wherever they
overlap. The terminator is separate. Shorter and longer names use the existing bounded
helpers up to 128, then memcpy. This avoids a second pass and preserves the separate
logic for omission, section numbers and symbol visibility.

## Placement

The [symbol addresses and sizes](shape.tsv) are from the actual sweep executables.
All tracked functions occupy eight distinct page offsets per arm. The five hot C
functions and B1's `wf_opt_ssa_finalize` where present match between arms at every pad.
Only pad 0 changes the page offsets of `wf_handle_directive` and `wf_warp_inactive_if`,
by −16 bytes on cc and +64 on opt. Keep that layout effect in mind when reading p0.
The combined size of `wf_fold_local_text_relocs`, `wf_build_elf` and the new packer on
cc is 9,691 bytes versus 9,697 originally. On opt the same sum is 9,755 versus 9,685.
These are function bytes, excluding alignment and constant tables.
