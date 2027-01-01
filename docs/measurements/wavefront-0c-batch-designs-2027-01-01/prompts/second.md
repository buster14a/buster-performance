Measure what the operators cost that the new lowering of function bodies can't handle. It is the second experiment of design/part-1.md, and the last before a build.

Read first: design/whole.md, design/part-1.md, design/RESULT-1.md and design/count/README.md in the record. The first experiment passed: 16.0 cycles a body token on
sqlite3.c and 15.8 on raddbg_main.c. In the budget, an operator that leaves its kernel goes to today's function for it at about 70 cycles, handover included: 1.2 M
cycles for 18,200 operators on sqlite3.c and 9.3 M for 131,700 on raddbg_main.c. Nobody has measured that.

Follow AGENTS.md: claim the experiment in a comment on buster#4961, and take the 9700X's lock for each run alone, for less than two minutes. Use buster at 9d4cb47a9,
where the recordings and the comparison are from. Search buster-performance and llm-memory for newer results first.

1. **An early check.** In today's compiler on the 9700X, count and time the functions that lower those operators, by kind (structures by value, bit-fields, floating point,
   mixed widths and casts, constants, indirect calls, ?:, division, the rest), on sqlite3.c and raddbg_main.c. Write down your prediction before you run it.
   **Stop here** if the functions alone cost more than 115 cycles an operator on raddbg_main.c, or 220 on sqlite3.c: then the design saves less than 2 M cycles on either.
2. **The handover.** Extend design/count/pipe4.c so that an operator that leaves is lowered by today's function, with its operands' values, in its own row and planned register, and
   its result goes on into later rounds. Operators with more than four micro-ops go to a side buffer. Load the real type and symbol tables rather than imitating them. Cover the
   kinds that hold most of the cost first, and say what stays open.
3. **Compare whole functions** with today's micro-ops on sqlite3.c, lnk.c and raddbg_main.c: the share of functions that are the same throughout, and the causes of the rest.
4. **Time it on the 9700X** as RESULT-1.md did: 11 fresh processes for each program, marks, chain and leaving operators together, with cycles an operator that leaves.
5. Put the measured numbers into design/count/budget.py and design/whole.md.

**Kill,** handover included: more than 115 cycles an operator that leaves on raddbg_main.c ends the design for RAD, more than 220 on sqlite3.c ends it altogether.

Write design/RESULT-2.md in the record, push it with the code to buster-performance's main, and push earlier versions on the way. Remove your files from the 9700X and release
the claim with the result. Change nothing in the compiler and open no pull request.

End with GO or NO-GO for a build, the new totals for both programs, what is still assumed, and the first slice that you would build.
