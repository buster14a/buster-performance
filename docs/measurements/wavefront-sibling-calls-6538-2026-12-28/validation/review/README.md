# Prototype and unwind controls for PR 6677

These checks address [the review](https://github.com/buster14a/buster/pull/6677#issuecomment-8151641831) on the [PR head](pr.log) and [combined tree](combined.log). The combined tree is `8528f7641b200264d9dd4458473d550092ef8648` from `git merge-tree --write-tree` of main `100934651f685136b7fdc3593431f3b2d56f5768` and PR head `6025215e924fe818fa0946b9796f6ee18cfe0468`. Both include the K-Emit and unwind changes in #6603 and #6609. The assembly and decoded frame rows matched across the two builds.

## Calls through fixed and unspecified prototypes

[signatures.c](signatures.c) has seven callers. [caller.c](caller.c) supplies the targets and checks their results from separate clang and GCC objects. In C17 the type `long (*)()` is compatible with `long (*)(double,int)`. Both parameters have types unchanged by the default promotions. The old-style pointer selects that target at runtime with a float and a short. The generated caller must convert those arguments to double and int.

For both CALL and CALL_IND, [B1](https://github.com/buster14a/buster/blob/6025215e924f/src/buster/compiler/opt/b1.c#L5548-L5562) sets `BUSTER_WF_IR_CALL_MAYBE_VARIADIC` if variadic or lacking a known prototype, including K&R. A fixed prototype has a front-end, compact or optimizer signature with no K&R or variadic marker. The [IR contract](https://github.com/buster14a/buster/blob/6025215e924f/src/buster/compiler/opt/ir.h#L802-L804) and [scalar selector](https://github.com/buster14a/buster/blob/6025215e924f/src/buster/compiler/opt/b2_soa.c#L2502-L2507) reserve **zero** for fixed prototypes. An unknown or variadic signature carries one plus the XMM argument count, so even an integer-only call has a nonzero marker. The ordinary call path subtracts one when setting al.

The [assembly](signatures-finline.asm) has the float and short promotions, al=1 and a call in both old-style wrappers. The integer-only case sets al=0 and calls. Both fixed prototypes jump, both variadic calls remain calls. The same holds [without inlining](signatures-fno-inline.asm). The [disabled control](signatures-fno-optimize-sibling-calls.asm) keeps all seven calls.

## A relaxed branch, three padded exits and a terminal return

The driver currently requests function alignment and supplies no internal block directives. [aligned.c](aligned.c) passes a synthetic physical stream and three explicit 64-byte alignments directly to the **unchanged** production encoder. It feeds the result to `wf_opt_codegen_record_eh`, `wf_eh_measure_special` and `wf_eh_write_special`. It asserts the event lengths against the instruction bytes and the direct jump's relocation. The wrapper puts the encoded bytes and emitted frame record in an ELF object for objdump and readelf. Only the normally relocated FDE starting address is set for display. [check.sh](check.sh) diffs readelf's decoded rows against [expected.rows](expected.rows).

The [encoded stream](aligned.asm) promoted a conditional branch to rel32. `wf_opt_enc_offset` includes the growth of earlier branches and all alignment through the exit. For each fixed-size exit, subtracting adjacent raw `op_off` entries excludes the next block's padding. The decoded rows below use hexadecimal text offsets and decimal counts.

| Exit | CFA switches to rsp+8 | Bytes | Body row resumes | NOP bytes | Next block |
| --- | --- | ---: | --- | ---: | --- |
| Direct sibling | 0x12 | 5 | 0x17 | 41 | 0x40 |
| Indirect sibling | 0x41 | 3 | 0x44 | 60 | 0x80 |
| Ordinary mid-return | 0x81 | 1 | 0x82 | 62 | 0xc0 |
| Terminal return | 0xc1 | 1 | End of function | 0 | — |

The body uses CFA = rbp + 16 with saved rbp at CFA − 16. The exit rows restore rbp. Each row keeps the return address at CFA − 8.

Run `bash check.sh SOURCE_TREE BUSTER_OPT WF_OBJCHECK` in this directory for each tree. Build the optimizing driver with the vector flags in that revision's build.sh and drivers.flags, as in wf_gates. Use Clang 23.1.4 and GNU binutils. The fixtures and checks ran in the cloud.
