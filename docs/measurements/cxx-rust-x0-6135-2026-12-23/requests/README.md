# X0.3: doing work on request

**The model is sound, and its pauses are too many for the plan's limit on one unit of two.** The design works a fact out
when something asks for it, and the asker pauses. `facts.cpp` takes the dependences between facts from clang's finished tree,
and `simulate.py` runs the design's own order of work over them.

| Test | Result on five units |
| --- | --- |
| Does code need something that wasn't settled before it is emitted? | No: 4,024 symbols and 234 references of clang's objects, 0 missing (`emission.tsv`) |
| Is a body's meaning worked out twice? | No |
| Does a request have no C++ rule behind it? | No: every kind has one (`rules.tsv`) |
| Circular requests | 1,010 of 1.7 million (`cycles.tsv`). Nearly all look into a class that is still being defined, or at a constant in it, which C++ allows. One is a recursive function template that asks for itself. None is a deduced return type |
| Nesting | 23 to 90 deep |

**The number of pauses** is in `runs.tsv`: 15,936 for `containers`, 61,539 for `llvm`. At the assumed 100 cycles they would
take 3.4% and 7.0% of the budget. X0.5 measured what one costs and which of them really stop the reader:
[4.2% and 9.7%](../budget), so that `llvm` stays over the limit of 5%.

**What `--unchecked` needs** (rows `unchecked` in `runs.tsv`; tokens in `../budget/needed.tsv`):

| | Containers | LLVM's headers |
| --- | ---: | ---: |
| Classes | 1,007, of them 732 instances | 836, of them 613 instances |
| Function bodies and initializers | 1,389 | 573 |
| Tokens of declarations to read | 40,070 of about 220,000 | 49,808 of about 339,000 |

**A `constexpr` function that calls itself is no circular request.** A function's meaning is a fact and is worked out once. An
evaluation isn't: it runs functions whose meaning is settled, with its own frames and arguments, so the same function can run
inside itself or twice with other arguments. `recursion.cpp` has functions that call themselves, each other and other
instances of themselves: 16 constants, no circular request.

**What the graph can't show:** constraint checks that clang made inside another check are counted with the outer one, so
constraints are undercounted. Work that clang left out, because its own order made it unnecessary, isn't in the graph.

```sh
clang++ -shared -fPIC -fno-rtti -std=c++17 -I/usr/lib/llvm-23/include requests/facts.cpp -o facts.so
X0=CORPUS requests/facts.sh facts.so FACTS
python3 -I requests/simulate.py UNIT FACTS/UNIT.facts FACTS/UNIT.nm table
```
