Design the whole compiler, from the bytes of the source to the object file, for the highest strict 0C throughput on the Zen 5 9700X: a cold process, one
thread, full C17, a standalone .o, generated code as good as today's. Today's design is one candidate and not the frame: keep what you would build again.

Design all parts together. What one stage leaves behind decides what the next one costs, so choose the data that passes between them first, and the stages
after that. Count every cost once.

**The budget.** sqlite3.c, 9,507,037 bytes, 671,739 tokens, takes about 47 to 49 M cycles at 5.46 GHz. The first three parts are an estimate from fitted prices:

| part | M cycles | what lowers it |
| --- | ---: | --- |
| instructions, about 104 M at 0.19 cycles | 20 | less work: fewer passes, checks and lookups, more in a vector |
| mispredictions, about 517 K at 33 | 17 | fewer decisions, or decisions that are known earlier |
| the rest: waits for loads, dependent chains, instruction supply | 9 | data layout, a smaller working set, shorter chains |
| kernel | 3.6 | fewer faults, less clearing and mapping |

By kind of work, in ms: kernel 0.61, lexer and names 1.45, preprocessor 1.84, declarations 0.83, function bodies 3.07, code and object 0.37, rest 0.47.
raddbg_main.c, 34.4 ms: kernel 4.05, lexer and names 7.39, preprocessor 6.73, declarations 5.04, bodies 7.45, code and object 1.12, rest 2.61.
Bodies were measured apart: once predicted they still take 95 instructions a body token on sqlite3.c and 138 on RAD's units, so prediction alone saves at most
23%, 15% and 12% of a cold sqlite3.c, lnk.c and raddbg_main.c.

2 GB/s on sqlite3.c is 26 M cycles in all. That takes about half of each of the four parts at once. It is the goal, not a promise: give what your design reaches.

The pack lists designs that were built and lost, among them one for a whole lowering in separate passes, which needed 2.8 times the operations. Use a part of a
lost design only if you name what is different now and why the recorded cause of the loss is gone.

**The idea to build it around,** which you may leave if it leads somewhere better:
{{ANGLE}}

Write, in this order:
1. The design in ten sentences: the stages, what each reads and writes, and what today's compiler does that this one never does.
2. The data between the stages: every structure with its fields and sizes, where it lies (registers, L1, L2), and how long it lives.
3. Each stage's hot loop as C with AVX-512 intrinsics, short where the pack has a loop that you keep. Hot code in bytes, and what shares the 32 KiB L1I with it.
4. The budget table: a row for each stage and one for the kernel, with instructions a token, mispredictions a token, waits and M cycles for sqlite3.c and for
   raddbg_main.c, today and in your design. The rows have to add up to your totals. Mark each number as measured (name the document) or assumed.
5. Full C17 and the GNU extensions of the corpora: which constructs leave the fast path, how that is noticed, how often it happens, and what it costs.
6. The parts on which most of the saving rests, at most four, largest first. For each one: the cheapest experiment that could refute it without the rest being
   built, the number that kills it, and what the whole design still reaches without it.
7. How today's compiler becomes this one in steps that each keep the objects identical, and which step pays first.

If the sum doesn't get under 40 M cycles, say so and name the part that holds it up.

End with one line of JSON, the last line of your answer, without a code fence:
RESULT: {"title": "...", "sqlite3_mcycles": -0.0, "raddbg_mcycles": -0.0, "confidence": 0.0, "kill": "..."}
Cycles are the change against today in millions, negative for a saving. Confidence is your probability that the 9700X shows at least half of the saving on
sqlite3.c. "kill" is the experiment for the largest part.
