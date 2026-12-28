# Second machine, 142caeee7

Ryzen 9 7940HS, vector, pinned Clang 23.1.4. No timings. The minipc
built the parent and checkpoint independently. buster-wf --test passed.
For counts and linked outputs use the commands in ../indexed and ../.
The first six fields in all 70 parent rows, all 14 fields in all 70
indexed rows and every byte of diagnostics.txt (five tile targets)
match Cloud. Every instrumented object matched its production object.
The default and tile targets 16, 31, 64, 257 also agree on Flash's
12 inputs (../controls/flash.txt) and the six new line diagnostics
(focused.txt, from line_jump_* in gates_fixtures.c). sha256.txt
records receipts without repeating the identical tables.

For init_again.c and vla_scope.c compile the corresponding _main.c
with Clang -O0. Compile the fixture with each driver, link the two
objects with GCC and run. The two outputs in this directory match
on both hosts with each version of both drivers. Both also matched
Clang -O0 and -O2 and GCC -O0. The buster objects are unchanged
between the parent and checkpoint on these inputs. The siblings
output is 32104 32145, checking cleanup order and which arrays remain live.

Cloud GCC 14.2 -O2 matched too. On the minipc GCC 16.2.1 20261122
-O2 crashed in literal_inside at +28 (load from address 4). Compiling
and running the unmodified parent init_again.c and init_again_main.c
reproduced the exact fault. Filtering that single pre-existing row in
the calling harness gave identical results for the other 20 rows with
GCC 16 -O2, including both new cases. Its full vla_scope.c matched.
The actual Wavefront tests keep every row.
