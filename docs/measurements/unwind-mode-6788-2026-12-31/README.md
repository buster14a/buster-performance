# PR #6816 (`neon/c-unwind-mode-6788`, #6788) 9700X qualification

- **PR head:** `e7b15de874c747319cf701ddfd9278339848d764` (`neon/c-unwind-mode-6788`, Dot `REVIEW CLEAR`)
- **Qualification join commit:** local two-parent merge `0c217565989d19799c253f20f8cc5260eeda09ba` (tree `abf704c462eaa2d05fed518592bdcd546057c311`)
- **Base (`origin/main`):** `6c8ecaa0a0b2cf7beaddca238058d9b3d29cd009` (tree `0031f6b79aa4d0ddbaca9b5a115f9531252d1c9d`)
- **Profile rationale:** `default` (`sqlite3,shell`) for `buster-cc` and `buster-opt -O2` because `#6816` adds `__attribute__((mode(unwind_word)))` handling in `lower.c`/`lower_c17.c`/`type_target.h` (neither lexer/preprocessor nor large/codegen change); `headers` for `buster-cxx`; `same-objects` for `runtime`.
- **Host:** AMD Ryzen 7 9700X (`benchpress`), staged Clang 23.1.4 (`4444af0bee44de2d`).

## Runtime (`samerun.sh`)

Ran `runtime/samerun.sh` on `benchpress` under `exclusive.sh` comparing the `buster-opt` `p0` builds (`c60db4943decbf6b` vs `25eedfae9c326a3f`) across `speedtest1.c`, `sqlite3.c`, all 34 Lua translation units, and `radbin_main.c` (`-O2` and `-O2 --wf-opt`): **74 same, 0 different** (`runtime/same-objects.txt`).
