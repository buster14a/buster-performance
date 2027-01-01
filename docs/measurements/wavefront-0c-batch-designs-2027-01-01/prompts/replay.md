Measure what a whole function costs once it is predicted. design.md says why and how. The scripts in the record's replay/ folder make the
inputs, measure them and print the tables: they were tested, so use them as they are, and mend them only if they are wrong. design.md has a first look at sqlite3.c from one short hold.
It left the question open. Yours has to decide it or say that it can't be decided this way.

Follow AGENTS.md: claim the experiment in a comment on buster#4961, and take the 9700X's lock for each run alone.

1. Look in buster-performance and llm-memory for a newer result. If this was measured since 1 January 2027, report that and stop.
2. Build buster-wf and buster-cc from today's main on the 9700X, with its clang and the flags of docs/commands/wavefront.md.
3. Preprocess sqlite3.c, raddbg_main.c and lnk.c there with "clang -E -P" and the flags of src/buster/tools/dev/corpora.h. In the two RAD
   units replace the word __alignof by __alignof__ if buster#6842 is still open.
4. Run prepare.sh for each, into /dev/shm. Take a smaller K where a unit with six copies is too large, and say so.
5. Run measure.sh in holds of at most 100 seconds until each input has 15 runs, spread over at least three holds.
6. Run fit.py. Check in this order, and stop at the first that fails to find out why: the control (0.95 to 1.05); instructions of runs 2 to 6
   within 1% of each other; the two halves of the runs give the same b6 / b1 within the interval.
7. Repeat sqlite3.c with K = 9 to see whether the cost still falls after the sixth run.

Push the record to buster-performance: the tables, runs.tsv, groups.tsv, hashes of the programs and inputs, no inputs. Remove your folder from
the 9700X and release the claim with the result in the comment.

End with: b6 / b1 and its interval for each unit, which row of design.md's "What decides" holds, the bound in M cycles and as a share of a cold
compile, and one sentence on whether designs for function bodies should be picked. Change nothing in the compiler.
