# Nested and adversarial inputs for #6582 and #6585

The parent here is still 1c4e6c05d. Use the same drivers and counters as
in ../indexed. The scope count now includes the reverse walk and steps
also count the statement reader's token visits when caching a for or
switch. Numbers are source operations on Cloud, with no speed claim.

Compile ../extended.c and generate files named SHAPE-N.c by running it
with SHAPE and N in that order. Use -std=gnu17. The range, escape and
switch shapes use 64, 128, 256, 512. The nested and computed shapes use
16, 32, 64, 128. Alias uses 1 and has a long backwards crossing. All 42
objects in parent.tsv linked and ran, as did these inputs with Clang
and GCC at -O0. indexed.tsv used the reverse scope walk in 95da316ac,
before adding the empty-switch trigger. All object bytes agreed. The
range test queries a proper subrange for each array. Its label count
is one less than N, plus one label just outside the scope.

Two more shapes, locals and shadow, use 64, 128, 256, 512. Each has
a switch with a group of locals before a sequence of cases. Shadow
nests switches and hides two names. before-links.tsv used a covered
prefix only for ordinary labels. after-links.tsv used a skip length
per binding, discarded on pop. For locals at 512, B1 went from
262,144 steps to 1,023. Shadow at large sizes hits another B1 limit
and falls back. Its counters therefore include only the work attempted
by B1. All 16 objects are unchanged and ran.

Compile ../boundaries.c and run it in an empty directory named boundaries.
Use the diagnostic comparison commands in ../indexed with this directory.
The generator combines loops, conditionals, switch and labels in the first
378 files, statement expressions in the next 252 and competing errors in
the last 20. ordering.txt records five differences found along the way.
A speculative walk diagnosed a later nesting error before a bad jump,
or missed the same error when the optimizer retried. The last two
differences arose with the case removed from edge0636.c, now edge0640.c.
The index now records peak depth. Only a query can report the error,
in its original order, also for a switch without a case.

boundaries.txt records the 1,300 results after both fixes and the B1 links.
All 554 failures matched status and complete diagnostic. All 746 accepted
objects matched the parent byte for byte. focused.txt includes the new
line_jump_order test. The required diagnostics gate on Cloud passed 89
diagnostics and 30 controls.
