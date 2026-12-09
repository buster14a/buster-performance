./compiler-release -c --lanes 1 a.c b.c && nm b.o
  shows: D unique_6irunique_567      (expected: D unique_6, as with one unit per command, --no-tape, clang)
