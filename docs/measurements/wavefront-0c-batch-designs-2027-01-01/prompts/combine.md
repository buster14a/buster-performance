Make one design for the whole compiler out of the answers in this directory, and cut it into parts that can be tested alone.

Read all whole-*.md and design-*.md here, ../pack.md where you need evidence, and the replay's results in the record that this prompt comes from.

1. List the mechanisms in all answers, each once, with the best argument for it, the part of the budget it lowers (instructions, mispredictions, waits, kernel),
   the stage it belongs to, and whether its numbers are measured or assumed. Drop those whose arithmetic fails or that repeat a recorded loss.
2. Two mechanisms can count the same saving, or need data layouts that exclude each other. Write down each such pair.
3. Choose the set that fits together and has the lowest honest total. Take the data between the stages from one of the whole designs, not from a mixture.
4. Write design-90.md: the whole design in the form that prompts/whole.md asks for, with one budget table whose rows add up, for sqlite3.c and raddbg_main.c.
5. Write design-91.md, design-92.md and so on, at most five: the parts on which the saving rests, each in the form that prompts/design.md asks for, so that its
   experiment needs nothing of the others. Say in each what the whole still reaches if this part fails. Order them by saving, largest first.
6. Write picks.md: what you took, and a line for each mechanism that you left out and why.

If the best honest total is above 40 M cycles for sqlite3.c, say that first. Change no code, and don't edit the answers.
