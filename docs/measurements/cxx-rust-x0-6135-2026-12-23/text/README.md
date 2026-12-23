# X0.1: how fast C's text pipeline is on C++

**30.8 user cycles a token over the 17 C++ units together** (30.6 to 31.0 over eight code placements). The stop rule was
45, and the budget assumed 36. So C's lexer, interner, preprocessor and bracket matcher can carry C++ as they are. The units
range from 25.7 (`ranges`) to 37.9 (`fmt`); on C, `raddbg_main.c` takes 20.2, `radbin_main.c` 27.0 and `sqlite3.c` 28.0.
All tables are in [`results.md`](results.md).

- **The tokens are right.** Every unit's expanded tokens equal clang's in number and digest (`tokens.tsv`). Four faults
  planted in the lexer and preprocessor were all found.
- **A whole process costs 33.5 user cycles a token,** without counters inside, with the tape for the C++ reader (about 3 of
  them), start-up and opening files.
- **Files cost more than planned:** about 17,600 kernel cycles each with everything the kernel does, against the plan's
  5,500. The `containers` unit opens 275 files and spends 4.7 M cycles in the kernel, `llvm` 375 and 6.5 M.
- **Whole processes** take 3.10 ms (`containers`) and 5.04 ms (`llvm`). `clang -fsyntax-only` takes 244 and 589 ms on the
  same files, and `clang -O0 -c` 281 and 634 ms. They do much more, of course: this is the text alone.
- **Code fetch is the largest loss:** 37% of the dispatch slots are empty because the instruction caches deliver nothing
  ([`../budget`](../budget)). C++'s many small headers make the four stages take turns every 72 to 179 tokens.

## How it was measured

`engine.patch` applies to buster at `33cbb676e2`. It lets the engine answer `__has_builtin` and its like as clang does, take
clang's C++ predefines, and lex raw strings, digit separators, literal suffixes, `<::` and the alternative operator names. It
also counts each stage (`x0.h`) and writes the C++ tape. The counters add about 10%.

```sh
text/build.sh ENGINE GENERATED OUT 528 1056 1584 2112 2640 3168 3696      # GENERATED: gen.py's output
X0=CORPUS text/clang-tokens.sh OUT; text/compare.py UNIT ENGINE_TOKENS CLANG_TOKENS.gz
text/time.sh prepare; exclusive.sh text/time.sh stages PAD                 # and whole PAD, clang UNIT
text/report.py OUT_DIR > text/results.md
```

`__LINE__` in a macro call over several lines is the call's first line to the engine and to gcc, and its last to clang. That
isn't an error of either; `compare.py` accepts it only where the engine's number is exactly that first line.
