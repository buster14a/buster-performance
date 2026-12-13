# The batch function's code by form

`objdump -d --no-show-raw-insn` of `foreign_debug_check_mixed_batch` (and of the caller, `*-range.s`, and of the
cold `foreign_debug_check_skipping_batch`):

- `main-mixed.s`, `main-range.s`, `main4-mixed.s`, `vec-mixed.s`, `vec2-mixed.s`, `vec3-mixed.s`, `vec3-range.s`,
  `vec4c-mixed.s`: the 9700X's Release compilers of those names (`../compilers.sha256`).
- `local-*.s`: Release builds with `BUSTER_HOST_ARCH=znver5` in the session's container (CI's clang 23.1.4) of each form
  (`local-v3` the third form, `local-v5` the fifth, `local-v7` to `local-v11` those forms, `local-bis*` the bisection's
  parts and main); `local-v3-mixed.s` matches `vec3-mixed.s` instruction for instruction.

The stack references in a form's partial-batch symbol reads (`(%rsp)` between the `test $0x1` and `test $0x80` of
`named`) are where it kept a lane's meaning in memory.
