# Negative controls

These tests used disposable compiler copies of the tested tree `fc5a61f02ab2d021e0a71fb58785a4d24afbd9f9`. Each copy had one planted change.
Build the host driver at `-O0` with the vector host flags, then use it to compile test units at `-O2 --opt-verify`.

| Change | v3 | v4 |
| --- | --- | --- |
| Clear the parent's matching-width mark on a repeated visit | SharedDeep32 mismatch, then signal 11 | SharedDeep32 mismatch, then signal 11 |
| Omit the mask that aligns the hidden pointer in `wf_ke_args` | 12/24 misaligned | 18/24 misaligned |

The first control clears `stack[depth - 1].has_whole` after the `seen` lookup if `!visit && depth && si.size > 16 && si.size == need`.
Compile `wide_abi.c` with `-DALL`, the target's `-march` and `-DWIDE`, Clang `-O0` on side a and the modified driver with
`-DCLEAN` on b. Link with the unmodified `abi_main.c` and run with line buffering. The first six mismatches name
`takeSharedDeep32_b` and the executable subsequently faults. The head driver gives exit 0 with no output in both links.

The second control keeps the reservation and address calculation but leaves out the final `AND_RI` on the register in
`wf_ke_args`. Run the fixed-frame union case from `alignment.c`, also with `--opt-strict`. Values stay correct in every
call. The assembly callee detects the misaligned pointer in half of the 32-byte calls and three quarters of the 64-byte
calls. With the head driver every pointer is aligned.
