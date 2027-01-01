Read the results of the 0C round and say what to do next, before anything is built.

Read: the answers and notes.md in ~/wf-exp/replay and ~/wf-exp/experiment-*, the records they name, buster#7187 with its comments, and buster#4961's
list of what not to reopen.

1. Check each GO against its record: does the measured saving follow from the samples, is the control within noise, was the baseline
   main's own? Treat a GO that fails one of these as a NO-GO.
2. For each GO that stands, name the files it changes and say whether they are the shared front end (lexer, names, preprocessor, declarations,
   object writer) or the -O0 walks over function bodies.
3. Apply these rules. No GO: build nothing and keep the money. Only walks: build now, and say what it means for step 4 of #7187. Front end below
   10%: build after step 2 of #7187. Front end of 10% or more: David decides before step 2, so write down what each order would repeat.
4. If several stand, take the one with the largest measured saving for the files it touches. Don't add savings of different designs.

Answer in under a page: the decision, the numbers it rests on, and what would change it. Write nothing on GitHub and start no build.
