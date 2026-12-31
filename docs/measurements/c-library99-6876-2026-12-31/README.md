# PR #6893 (`codex/c-library99-6876`, #6876) 9700X qualification

- **PR head:** `7b752d947c5d54d4e95cd55689e2e20e9b9b3e42` (`codex/c-library99-6876`, Dot `REVIEW CLEAR`)
- **Qualification join commit:** local two-parent merge `fcbc7bb1b4d13b039a3c967405f478076f4c5bbc` (tree `5537166980e1d1d66bc086a175ddd73727921fad`)
- **Base (`origin/main` at sweep start):** `cf84e6295efcdb0d440e89f792ff1464986145e4` (tree `938c67dc4099361f98ec466213361f2a0693caf2`)
- **Profile rationale:** `default` (`sqlite3,shell`) for `buster-cc` and `buster-opt -O2` because `#6893` changes only `src/buster/compiler/intern.c` (+9 lines for C99 `nexttoward`/`scalbln`/`remquo` library builtin declarations — neither lexer/preprocessor nor codegen/large change); `headers` for `buster-cxx`; `same-objects` for `runtime`.
- **Host:** AMD Ryzen 7 9700X (`benchpress`), staged Clang 23.1.4 (`4444af0bee44de2d`), rebuilt `wf_bench` from `cf84e6295` (#7177).

## Runtime (`samerun.sh`)

Ran `runtime/samerun.sh` on `benchpress` under `exclusive.sh` comparing the `buster-opt` `p0` builds (`25eedfae9c326a3f` vs `ad6bd289d2e8e99d`) across `speedtest1.c`, `sqlite3.c`, all 34 Lua translation units, and `radbin_main.c` (`-O2` and `-O2 --wf-opt`): **74 same, 0 different** (`runtime/same-objects.txt`).
