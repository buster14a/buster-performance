Design the whole Wavefront compiler for the highest strict 0C throughput on the 9700X. This session makes the design, and nobody gives it an idea to start from.

1. Read pack.md in your folder: the measurements, and every design that was built and lost. Read replay/RESULTS.md in the record.
2. Read prompts/whole.md in the record. It has the budget, what the design has to contain, and its form. Where it has {{ANGLE}}, nothing is given.
3. If your folder has answers (whole-*.md, design-*.md), they are ideas from authors who couldn't open the source or a record. Use what is good, and no more.
4. Read the source in src/buster/compiler/ for each assumption that the design rests on, and count instead of assuming. Small programs that count
   something on this computer are fine. Time nothing on the 9700X, and change no compiler code.

Write design/whole.md in the record: the design, with one budget table whose rows add up for sqlite3.c and raddbg_main.c. Then design/part-1.md and on, at most
five: the parts on which the saving rests, largest first, each in the form that prompts/design.md asks for, so that each can be tested without the others. Say
in each what the whole still reaches if that part fails.

Write a first whole version early and push it to buster-performance's main. Improve it from there, and push each better version. Don't commit pack.md: it has
private notes.

End with the total for both programs, which share of it is measured and which assumed, the part to test first, and what you are least sure of.
