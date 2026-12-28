# Checkpoint recovery drill, 2026-12-28

A test of the "Checkpoints" rule in buster's `docs/commands/agent-sessions.md` (buster14a/buster#6648): can a new session
go on from the pushed state alone? It is no timing and no qualification of the compiler.

- **Task:** compile each value fixture `X.c` with `buster-cc`, link it with clang's `X_main.c`, and compare the output
  with an all-clang build: 215 pairs. Compiler source: buster 9c1d795e with this pull request's documentation, built for
  x86-64-v3 at `-O1` in a cloud container.
- **Checkpoint:** the script and the message went to a `-wip` branch, the rows of pairs 1-40 to a second repository. Both
  remotes were local bare repositories, not GitHub.
- **Interruption:** the run of pairs 41-215 got SIGKILL after 15 rows. Its clone, compiler and rows were deleted.
- **Recovery:** new clones of the two remotes, and the `Build:` and `Run:` lines of the message, run as they stand.
- **Result:** the rebuilt compiler had the same bytes, and `part1.tsv` + `part2.tsv` equals `uninterrupted.tsv`, a run
  without interruption. 214 pairs equal; `asm_ident.c` refused, as it uses `asm` as an identifier and the script passes no
  strict `-std`.
- **A first try didn't count:** its kill named a wrong process group, so the run ended only when its directory went.
- **Not shown:** the same script played both sessions, so this checks the pushed state and commands, not whether an agent
  writes a message that is good enough.

`cat part1.tsv part2.tsv | cmp - uninterrupted.tsv` checks the result.
