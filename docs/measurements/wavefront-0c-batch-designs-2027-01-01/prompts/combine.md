Design the whole compiler, and cut the design into parts that can be tested alone. The answers in ~/wf-batch/out are ideas and arguments for it, not a
majority to follow: none of their authors could open the source or a record, and you can. Write all your files there.

Read all whole-*.md and design-*.md in that folder, SEED.md beside this prompt's folder (one more answer, with no more weight than the others), ~/wf-batch/pack.md, and replay/RESULTS.md beside this prompt's folder. Then read the source in
src/buster/compiler/ of the buster clone wherever an answer assumes something about it, and count instead of assuming. If you see a better design than any of
them, take yours.

1. List the mechanisms in all answers, each once, with the best argument for it, the part of the budget it lowers (instructions, mispredictions, waits, kernel),
   the stage it belongs to, and whether its numbers are measured or assumed. Drop those whose arithmetic fails or that repeat a recorded loss.
2. Two mechanisms can count the same saving, or need data layouts that exclude each other. Write down each such pair.
3. Choose the set that fits together and has the lowest honest total. Take the data between the stages from one of the whole designs, not from a mixture.
4. Write design-90.md: the whole design in the form that prompts/whole.md asks for, with one budget table whose rows add up, for sqlite3.c and raddbg_main.c.
5. Write design-91.md, design-92.md and so on, at most five: the parts on which the saving rests, each in the form that prompts/design.md asks for, so that its
   experiment needs nothing of the others. Say in each what the whole still reaches if this part fails. Order them by saving, largest first.
6. Write picks.md: what you took, and a line for each mechanism that you left out and why.

If the best honest total is above 40 M cycles for sqlite3.c, say that first. Change no code, and don't edit the answers. Time nothing on the 9700X:
the experiments do that.
