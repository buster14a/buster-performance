./compiler-release -c --lanes 1 a.c b.c && clang a.o b.o -o p && ./p
  prints: vVERSION_MAJOR.VERSION_MINOR feature=0     (expected: v3.14 feature=1, as with one unit per command, --no-tape, clang)
