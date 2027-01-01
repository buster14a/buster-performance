Design one change to Wavefront that raises strict 0C throughput on the Zen 5 9700X: a cold process, one thread, full C17, a
standalone .o, generated code as good as today's. You may redesign any part, or several at once.

sqlite3.c today (the head of #6997): 9,507,037 bytes, 671,739 tokens, 8.66 ms, about 47.3 M cycles at 5.46 GHz, about 510 K
mispredictions. Milliseconds by kind of work: kernel 0.61, lexer and names 1.45, preprocessor 1.84, declarations 0.83,
function bodies 3.07, code and object 0.37, rest 0.47. Cycles a token, kernel included: 70 today, 47 if no branch were ever
mispredicted, 39 at 2 GB/s, 26 at 3 GB/s.

Measured after the pack was made, by lowering each function six times in a row with the same instructions: the sixth run of all bodies costs 0.51 of the first
on sqlite3.c (20.9 to 10.7 M cycles, 281 to 9 K mispredictions), 0.64 on lnk.c and 0.68 on raddbg_main.c. So perfect prediction of bodies would save at most
23%, 15% and 12% of a cold compile, and what stays is work: 95 instructions a body token on sqlite3.c, 138 on the two RAD units, at 4.3 to 4.8 a cycle.
A misprediction in bodies is worth 37 to 40 cycles. Declarations, loops and jumps behave like simple statements. A design for bodies has to lower instructions too,
or say why it gets a third of what prediction can give.

The pack lists designs that were built and lost. Propose one of them again only if you name the new mechanism and say why the
recorded cause of the loss doesn't apply to it. Turning a branch into data has lost here whenever it lengthened the chain
that the next branch waits for, or added more than about 150 instructions for each misprediction it saved.

Your starting point, which you may leave if it leads somewhere better:
{{ANGLE}}

The 47 to 49 M cycles of sqlite3.c are about 20 of instructions (104 M at 0.19), 17 of mispredictions, 9 of waits for loads, dependent chains and instruction supply, and
3.6 in the kernel (the first three estimated from fitted prices). Any of them is a fair target. Say which ones your change lowers, and which it raises.

Write, in this order:
1. The mechanism in at most five sentences, and which decisions or which work it removes rather than moves.
2. The data layout and the hot loop, as C with AVX-512 intrinsics. The size of the hot code in bytes.
3. For each stage touched: instructions and mispredictions a token before and after. Mark each number as measured (name the
   document) or assumed.
4. Predicted change in cycles on sqlite3.c and on raddbg_main.c, with the arithmetic shown, the mechanism's own cost included.
   Give no GB/s figure that these rows don't add up to.
5. The C17 cases that break it, how each is detected, and what that costs.
6. The cheapest experiment that could refute it, in under 300 lines, and the number that kills it.

If you find nothing worth 5% on sqlite3.c, say so and give the best bound you can prove from the pack: that is a useful answer.

End with one line of JSON, the last line of your answer, without a code fence:
RESULT: {"title": "...", "sqlite3_mcycles": -0.0, "raddbg_mcycles": -0.0, "confidence": 0.0, "kill": "..."}
Cycles are in millions, negative for a saving, 0 when you propose nothing. Confidence is your probability that the 9700X shows at
least half of the saving on sqlite3.c.
