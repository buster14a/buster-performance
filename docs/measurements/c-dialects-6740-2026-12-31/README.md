# PR #6776 (`neon/c-dialects-6740`, #6740) 9700X qualification

- **PR head:** `5b55c5f9150ac71009f5c7e1645e49760cabf835` (`neon/c-dialects-6740`, Dot `REVIEW CLEAR`)
- **Qualification join commit:** local two-parent merge `e5795e9d711babed2ee5382d170c38ef5faf18a0` (tree `0a1940537d85547bc23b3d6af92fe2f37722ab80`)
- **Base (`origin/main`):** `00bf30388af6023b859c7a0a6eb4bf7314fd1502` (tree `abf704c462eaa2d05fed518592bdcd546057c311`)
- **Profile rationale:** `text` (`sqlite3,shell,lua33,musl1336,ctest220`) for `buster-cc` and `buster-opt -O2` because `#6776` modifies lexer/preprocessor (`lex.c`/`pp.c`) dialect handling; `headers` for `buster-cxx`; `same-objects` for `runtime`.
- **Host:** AMD Ryzen 7 9700X (`benchpress`), staged Clang 23.1.4 (`4444af0bee44de2d`).

## Runtime (`samerun.sh`)

Ran `runtime/samerun.sh` on `benchpress` under `exclusive.sh` comparing the `buster-opt` `p0` builds (`25eedfae9c326a3f` vs `afa73c151609bdaf`) across `speedtest1.c`, `sqlite3.c`, all 34 Lua translation units, and `radbin_main.c` (`-O2` and `-O2 --wf-opt`): **74 same, 0 different** (`runtime/same-objects.txt`).
