Goal: find out whether the design in design.md can take at least 5% off a cold compile of sqlite3.c without slowing
raddbg_main.c. Try to refute it: a clean "no" is a full success. refute-*.md hold reviews of it; use what they found.

Follow AGENTS.md: claim the experiment in a comment on buster#4961 and take the 9700X's lock for each run alone. Read buster#7187 first, whose
steps join the drivers: change nothing that belongs to it.

1. Search buster-performance and llm-memory for the same mechanism. If it was measured, report that and stop.
2. Measure its ceiling first on today's main: emulate "this work is free", and price the mechanism's own cost apart from that.
3. Write down the instructions, mispredictions and cycles that you predict before you run anything.
4. Build the smallest version on real recorded data. Its baseline has to match main's own time for the same stages within 5%. If
   it doesn't, mend the baseline first.
5. Compare at four code placements, interleaved, with a second copy of the same binary as the control.
6. Stop at the kill number. Don't tune a refuted design.

Push the record to buster-performance, with the disposable patch in it and nothing in buster. Release the claim with the result in the comment.

End with GO or NO-GO, predicted against measured, the one cause, and which files of src/buster/compiler/ a real build would change. Open no
pull request.
