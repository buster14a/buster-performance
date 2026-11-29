# Tier 1 instruction selection and maximal munch

The native parent is buster14a/buster@cc7d4ffb449c1f57d8d867c2ad2bf6dc6bfebc7f. A capture at the production pattern selector records the function size, node number, IR operator and type, grammar rule, candidate count, chosen candidate number, fallback flag and every candidate’s machine rule. Each compiler ran in Release on the locked Ryzen 7 9700X with one compilation lane. Within each paired run, both compilers wrote debug objects from the same working directory. The comparison checks every node in order, including its full candidate-rule list and the exact selected index.


## Classifying supported single-pattern leaves

A zero-child goal selects the single concrete machine pattern. It covers unconditional branches, lifetime markers, symbol addresses, stack saves, fences, unreachable blocks and the directly supported parameter, phi and return cases. The ABI, machine operands and cost still come from the original candidate generator. The original precedence of unsupported-node errors is preserved.

| Passes | Corpus | Selected nodes | Parent maximal munch | Candidate maximal munch | Reduction |
| --- | --- | ---: | ---: | ---: | ---: |
| default | lua | 77,839 | 30,699 | 12,357 | 59.7% |
| default | sqlite | 323,431 | 115,581 | 42,228 | 63.5% |
| default | musl | 114,754 | 55,897 | 27,230 | 51.3% |
| all | lua | 76,245 | 30,433 | 12,161 | 60.0% |
| all | sqlite | 306,076 | 110,195 | 38,836 | 64.8% |
| all | musl | 107,878 | 53,511 | 25,523 | 52.3% |

The selected index and all available machine rules matched at all 1,006,223 nodes. The six runs also matched every object, standard output and diagnostic byte. The newly covered operations, summed across both configurations, were IR_BR (103,130), IR_PHI (46,725), IR_PARAM (28,782), IR_SYMBOL_ADDR (25,372), IR_RET (23,732), IR_LIFETIME (9,876), IR_BR_INDIRECT (328), IR_FENCE (22), IR_STACK_SAVE (14). The selector passed 1,530,046 checks and reproduced the frozen digest d15b788da26467e5 for 5,957 plans. Three pipeline seeds ran with the Clang cross-check. In a separate 19-node verified fixture, changing the baked grammar action, state, goal or missing production was detected even when the independent fallback could emit equivalent code.

[Complete captures, candidate and probe patches, native tests, fixture mutations and object manifests](supported-records.tar.xz)

## Complete source selection with single-pattern leaves

The production `benchmark-tier1-select-source` command ran on Lua, SQLite and musl with the Release compilers on the 9700X. Each ratio divides the candidate’s measurement per IR instruction by the parent’s, then takes the median of three paired rounds. Both compiled the same set of functions. The bottom-up rewrite checks reported zero mismatches and zero uncovered nodes.

| Corpus | Selected functions | Instructions | Wall time | Core cycles | Retired instructions |
| --- | ---: | ---: | ---: | ---: | ---: |
| lua | 1,096 | 97,441 | 0.9875 | 0.9875 | 0.9958 |
| sqlite | 2,666 | 448,699 | 0.9815 | 0.9817 | 0.9985 |
| musl | 2,756 | 235,335 | 0.9848 | 0.9849 | 0.9960 |

[Inputs, native commands and all paired samples](supported-source-selection.tar.xz)

## Complete source selection including ABI-specific calls

The production `benchmark-tier1-select-source` command ran on Lua, SQLite and musl with the Release compilers on the 9700X. Each ratio divides the candidate’s measurement per IR instruction by the parent’s, then takes the median of three paired rounds. Both compiled the same set of functions. The bottom-up rewrite checks reported zero mismatches and zero uncovered nodes.

| Corpus | Selected functions | Instructions | Wall time | Core cycles | Retired instructions |
| --- | ---: | ---: | ---: | ---: | ---: |
| lua | 1,096 | 97,441 | 0.9870 | 0.9912 | 0.9946 |
| sqlite | 2,666 | 448,699 | 0.9862 | 0.9858 | 0.9985 |
| musl | 2,756 | 235,335 | 0.9840 | 0.9846 | 0.9960 |

[Inputs, native commands and all paired samples](calls-source-selection.tar.xz)

## ABI-specific call productions

Three additional grammar leaves represent ordinary calls, inline assembly bodies and machine-row calls. The same ABI checks select their concrete kind for both the classifier and the independent candidate walk. The chosen grammar rule supplies that kind to the pattern builder.

| Passes | Corpus | Selected nodes | Parent maximal munch | Candidate maximal munch | Reduction |
| --- | --- | ---: | ---: | ---: | ---: |
| default | lua | 77,839 | 30,699 | 4,957 | 83.9% |
| default | sqlite | 323,431 | 115,581 | 25,461 | 78.0% |
| default | musl | 114,754 | 55,897 | 20,203 | 63.9% |
| all | lua | 76,245 | 30,433 | 4,740 | 84.4% |
| all | sqlite | 306,076 | 110,195 | 21,830 | 80.2% |
| all | musl | 107,878 | 53,511 | 18,488 | 65.5% |

The selected index and all available machine rules matched at all 1,006,223 nodes. The six runs also matched every object, standard output and diagnostic byte. The newly covered operations, summed across both configurations, were IR_BR (103,130), IR_CALL (56,858), IR_PHI (46,725), IR_PARAM (28,782), IR_SYMBOL_ADDR (25,372), IR_RET (23,732), IR_LIFETIME (9,876), IR_CALL_INDIRECT (5,798), IR_BR_INDIRECT (328), IR_FENCE (22), IR_STACK_SAVE (14). The selector passed 1,530,046 checks and reproduced the frozen digest d15b788da26467e5 for 5,957 plans. Three pipeline seeds ran with the Clang cross-check. In a separate 19-node verified fixture, changing the baked grammar action, state, goal or missing production was detected even when the independent fallback could emit equivalent code. A second verified function exercised 16 ordinary calls. Mutating the call rule’s kind was detected at all 16 calls even though every node still selected a grammar production. The call fixture also detected changes to its action, state, goal and missing production.

[Complete captures, candidate and probe patches, native tests, fixture mutations and object manifests](calls-records.tar.xz)

## End-to-end compilation with single-pattern leaves

Each cell compares five paired rounds of three ordinary compiler processes on the locked 9700X. The table gives the median change in user cycles for a single-lane Tier 1 debug build relative to the parent. All 2,742 objects, standard output and diagnostics matched.

| Corpus | Default passes | All passes |
| --- | ---: | ---: |
| lua | +0.240% | +0.144% |
| sqlite | +0.248% | +0.206% |
| musl | +0.091% | +0.128% |

[Native compiler runs, input commands and object manifests](compile-supported.tar.xz)

## Complete source selection including conversions

The production `benchmark-tier1-select-source` command ran on Lua, SQLite and musl with the Release compilers on the 9700X. Each ratio divides the candidate’s measurement per IR instruction by the parent’s, then takes the median of three paired rounds. Both compiled the same set of functions. The bottom-up rewrite checks reported zero mismatches and zero uncovered nodes.

| Corpus | Selected functions | Instructions | Wall time | Core cycles | Retired instructions |
| --- | ---: | ---: | ---: | ---: | ---: |
| lua | 1,096 | 97,441 | 0.9958 | 0.9931 | 0.9958 |
| sqlite | 2,666 | 448,699 | 0.9921 | 0.9921 | 0.9994 |
| musl | 2,756 | 235,335 | 0.9948 | 0.9948 | 0.9968 |

[Inputs, native commands and all paired samples](converts-source-selection.tar.xz)

## End-to-end compilation with ABI-specific call rules

Each cell compares five paired rounds of three ordinary compiler processes on the locked 9700X. The table gives the median change in user cycles for a single-lane Tier 1 debug build relative to the parent. All 2,742 objects, standard output and diagnostics matched.

| Corpus | Default passes | All passes |
| --- | ---: | ---: |
| lua | +0.130% | +0.025% |
| sqlite | +0.233% | +0.094% |
| musl | +0.056% | +0.107% |

[Native compiler runs, input commands and object manifests](compile-calls.tar.xz)

## Copy, negation and conversion productions

A supported copy, integer negation or complement has one concrete machine pattern. Truncation is admitted when its producer cannot supply a second narrow-arithmetic pattern. Sign extension is admitted for terminal producers that cannot fold a load, truncation or signed arithmetic tree.

| Passes | Corpus | Selected nodes | Parent maximal munch | Candidate maximal munch | Reduction |
| --- | --- | ---: | ---: | ---: | ---: |
| default | lua | 77,839 | 30,699 | 2,681 | 91.3% |
| default | sqlite | 323,431 | 115,581 | 12,310 | 89.3% |
| default | musl | 114,754 | 55,897 | 15,670 | 72.0% |
| all | lua | 76,245 | 30,433 | 3,177 | 89.6% |
| all | sqlite | 306,076 | 110,195 | 13,746 | 87.5% |
| all | musl | 107,878 | 53,511 | 15,469 | 71.1% |

The selected index and all available machine rules matched at all 1,006,223 nodes. The six runs also matched every object, standard output and diagnostic byte. The newly covered operations, summed across both configurations, were IR_BR (103,130), IR_CALL (56,858), IR_PHI (46,725), IR_PARAM (28,782), IR_SYMBOL_ADDR (25,372), IR_RET (23,732), IR_TRUNC (12,350), IR_SEXT (12,070), IR_LIFETIME (9,876), IR_COPY (7,096), IR_CALL_INDIRECT (5,798), IR_NEG (789), IR_BR_INDIRECT (328), IR_NOT (321), IR_FENCE (22), IR_STACK_SAVE (14). The selector passed 1,530,046 checks and reproduced the frozen digest d15b788da26467e5 for 5,957 plans. Three pipeline seeds ran with the Clang cross-check. In a separate 19-node verified fixture, changing the baked grammar action, state, goal or missing production was detected even when the independent fallback could emit equivalent code. A separate 19-node function exercises truncation, sign extension, copies, negation and complement. It detected all four mutations at all 19 nodes.

[Complete captures, candidate and probe patches, native tests, fixture mutations and object manifests](converts-records.tar.xz)

## Synthetic instruction widths with single-pattern leaves

The production benchmark generated each shape at fifteen step counts on the locked Ryzen 7 9700X. The table gives the median of three paired changes in TSC ticks per IR instruction. Instruction counts, output records and bytes, spill and reload counts and both reported memory peaks matched in every pair. The candidate met the parent in 26 of 45 selection cells and 25 of 45 complete cells.

| Requested steps | chain selection | chain complete | pressure selection | pressure complete | wide selection | wide complete |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 1 | -5.274% | -0.591% | -3.183% | +0.912% | -5.009% | -0.822% |
| 2 | -4.953% | +0.173% | -2.146% | +1.169% | -5.667% | -1.297% |
| 7 | +0.114% | -0.401% | -0.331% | +0.949% | -3.911% | -1.804% |
| 15 | +0.704% | +2.411% | +0.914% | +1.364% | +1.036% | +1.835% |
| 16 | +0.022% | -0.293% | -0.084% | -1.085% | -1.787% | -1.814% |
| 17 | +1.108% | +1.142% | +0.702% | +0.635% | -1.423% | -1.710% |
| 31 | -0.065% | -0.305% | +0.844% | +0.195% | +0.081% | -0.057% |
| 32 | +0.267% | +0.361% | +0.224% | +1.037% | -0.350% | -2.744% |
| 63 | -1.616% | -1.422% | -0.218% | -2.416% | +4.027% | -1.966% |
| 64 | -1.213% | -1.382% | -0.457% | +0.380% | +4.164% | -1.685% |
| 127 | -0.480% | -0.026% | -0.041% | -0.304% | +6.177% | +1.270% |
| 256 | -0.129% | -0.634% | -0.300% | +0.285% | +7.082% | +0.126% |
| 1024 | -0.671% | -1.253% | +0.222% | +0.459% | +6.043% | +1.485% |
| 2048 | -2.624% | -0.149% | -0.831% | -0.089% | +2.721% | +0.779% |
| 8192 | -1.128% | -0.115% | -0.671% | +0.129% | +0.663% | -0.529% |

[Native paired measurements and commands](supported-widths.tar.xz)

## End-to-end compilation with conversion rules

Each cell compares five paired rounds of three ordinary compiler processes on the locked 9700X. The table gives the median change in user cycles for a single-lane Tier 1 debug build relative to the parent. All 2,742 objects, standard output and diagnostics matched.

| Corpus | Default passes | All passes |
| --- | ---: | ---: |
| lua | +0.140% | -0.029% |
| sqlite | +0.153% | -0.010% |
| musl | +0.008% | +0.012% |

[Native compiler runs, input commands and object manifests](compile-converts.tar.xz)

## Synthetic instruction widths with ABI-specific calls

The production benchmark generated each shape at fifteen step counts on the locked Ryzen 7 9700X. The table gives the median of three paired changes in TSC ticks per IR instruction. Instruction counts, output records and bytes, spill and reload counts and both reported memory peaks matched in every pair. The candidate met the parent in 23 of 45 selection cells and 15 of 45 complete cells.

| Requested steps | chain selection | chain complete | pressure selection | pressure complete | wide selection | wide complete |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 1 | -3.692% | +3.174% | +0.180% | +2.002% | -0.646% | +1.981% |
| 2 | +2.258% | +3.078% | +2.747% | +2.431% | -2.204% | +1.946% |
| 7 | +3.513% | +1.989% | +4.008% | +2.059% | -0.998% | -0.241% |
| 15 | +1.819% | +2.284% | +2.561% | +1.084% | -0.256% | +1.414% |
| 16 | +1.739% | +2.268% | +1.404% | +0.340% | +2.057% | +2.855% |
| 17 | +2.188% | +1.617% | +2.662% | +0.917% | -1.582% | +0.118% |
| 31 | -0.148% | +0.728% | +2.034% | +1.371% | -4.581% | +0.425% |
| 32 | -0.043% | +0.306% | +2.002% | +0.464% | -2.915% | +0.053% |
| 63 | -1.427% | -0.584% | +2.038% | -0.310% | -0.995% | +1.819% |
| 64 | -1.337% | -1.561% | +1.681% | -1.557% | +1.048% | +0.224% |
| 127 | -1.450% | -0.093% | +1.403% | +0.630% | +0.623% | +1.655% |
| 256 | -2.908% | -1.389% | +1.539% | -0.828% | -0.679% | +1.352% |
| 1024 | -1.475% | -0.971% | +1.565% | -0.694% | -0.924% | +1.356% |
| 2048 | -0.816% | -0.878% | +0.339% | -0.820% | -1.856% | +0.721% |
| 8192 | -0.547% | -1.100% | -0.176% | -0.402% | -0.052% | -0.306% |

[Native paired measurements and commands](calls-widths.tar.xz)

## Source selection with floating-point productions and deferred visits

The production `benchmark-tier1-select-source` command ran on Lua, SQLite and musl with the Release compilers on the 9700X. Each ratio divides the candidate’s measurement per IR instruction by the parent’s, then takes the median of three paired rounds. Both compiled the same set of functions. The bottom-up rewrite checks reported zero mismatches and zero uncovered nodes.

| Corpus | Selected functions | Instructions | Wall time | Core cycles | Retired instructions |
| --- | ---: | ---: | ---: | ---: | ---: |
| lua | 1,096 | 97,441 | 0.9924 | 0.9925 | 0.9971 |
| sqlite | 2,666 | 448,699 | 0.9921 | 0.9922 | 1.0007 |
| musl | 2,756 | 235,335 | 0.9922 | 0.9921 | 0.9948 |

[Inputs, native commands and all paired samples](float-source-selection.tar.xz)

## Source selection with initialization limited to populated candidate slots

The production `benchmark-tier1-select-source` command ran on Lua, SQLite and musl with the Release compilers on the 9700X. Each ratio divides the candidate’s measurement per IR instruction by the parent’s, then takes the median of three paired rounds. Both compiled the same set of functions. The bottom-up rewrite checks reported zero mismatches and zero uncovered nodes.

| Corpus | Selected functions | Instructions | Wall time | Core cycles | Retired instructions |
| --- | ---: | ---: | ---: | ---: | ---: |
| lua | 1,096 | 97,441 | 0.9965 | 0.9966 | 0.9961 |
| sqlite | 2,666 | 448,699 | 0.9981 | 0.9985 | 0.9996 |
| musl | 2,756 | 235,335 | 0.9961 | 0.9962 | 0.9969 |

[Inputs, native commands and all paired samples](candidateinit-source-selection.tar.xz)

## Source selection with early control-flow classification

The production `benchmark-tier1-select-source` command ran on Lua, SQLite and musl with the Release compilers on the 9700X. Each ratio divides the candidate’s measurement per IR instruction by the parent’s, then takes the median of three paired rounds. Both compiled the same set of functions. The bottom-up rewrite checks reported zero mismatches and zero uncovered nodes.

| Corpus | Selected functions | Instructions | Wall time | Core cycles | Retired instructions |
| --- | ---: | ---: | ---: | ---: | ---: |
| lua | 1,096 | 97,441 | 0.9874 | 0.9873 | 0.9766 |
| sqlite | 2,666 | 448,699 | 0.9896 | 0.9895 | 0.9859 |
| musl | 2,756 | 235,335 | 0.9848 | 0.9847 | 0.9835 |

[Inputs, native commands and all paired samples](earlyjump-source-selection.tar.xz)

## Floating-point load, store and binary productions

The grammar chooses a register or a foldable memory operand for floating add, subtract, multiply and divide. A right load takes priority. Add and multiply can use a left load. A store or load through a walked address retains its corresponding address pattern. The classifier also covers floating negation, undefined values and constants. The baked grammar has 1,029 states, 218 rules and 38,729 entries.

Newly classified nodes are checked in their original dependency order, including any that a later expression absorbs. On a preliminary build, deferring a previously generic floating-point node reordered the production trace. The tables below are from the corrected build. Both executables used identical object output directories so their DWARF compilation-directory fields matched.

| Passes | Corpus | Visited nodes | Parent maximal munch | Conversion version | Floating-point version |
| --- | --- | ---: | ---: | ---: | ---: |
| default | lua | 77,839 | 30,699 | 2,681 | 2,145 |
| default | sqlite | 323,431 | 115,581 | 12,310 | 10,917 |
| default | musl | 114,754 | 55,897 | 15,670 | 7,667 |
| all | lua | 76,245 | 30,433 | 3,177 | 2,696 |
| all | sqlite | 306,076 | 110,195 | 13,746 | 12,415 |
| all | musl | 107,878 | 53,511 | 15,469 | 7,615 |

The floating-point version reduced maximal-munch visits by 89.0% overall, to 43,455. All 1,006,223 full candidate lists and selected indices matched the parent in visit order. All 2,742 debug objects and both output streams were byte-identical. The frozen plans and 1,530,046 selector checks passed, along with emission, liveness, masks and three Clang-backed pipeline seeds.

A 14-node verified function exercises a right-hand load, commuted left-hand load, a load with two uses, and both walked loads and stores. Changing the loaded side, the register rule or either address action caused its independent choice check to fail. The two existing 19-node fixtures also detected their eight changes to the direct and conversion rules. The optimized host fixture driver checked a further 7,362 nodes from 251 verified repository inputs.

[Grammar and probe source, fixed fixtures, mutation results, per-node captures and object checksums](floating-productions.tar.xz)

## Source selection with floating-point productions in dependency order

The production `benchmark-tier1-select-source` command ran on Lua, SQLite and musl with the Release compilers on the 9700X. Each ratio divides the candidate’s measurement per IR instruction by the parent’s, then takes the median of three paired rounds. Both compiled the same set of functions. The bottom-up rewrite checks reported zero mismatches and zero uncovered nodes.

| Corpus | Selected functions | Instructions | Wall time | Core cycles | Retired instructions |
| --- | ---: | ---: | ---: | ---: | ---: |
| lua | 1,096 | 97,441 | 0.9961 | 0.9960 | 1.0015 |
| sqlite | 2,666 | 448,699 | 0.9940 | 0.9940 | 1.0051 |
| musl | 2,756 | 235,335 | 0.9931 | 0.9930 | 1.0011 |

[Inputs, native commands and all paired samples](ordered-source-selection.tar.xz)

## Production selection by function size with single-pattern leaves

Five alternating paired rounds ran single-lane Tier 1 compilation on the locked 9700X. Each measurement brackets verified instruction selection on a production function. For each size band, the table gives the median paired ratio of summed TSC ticks across Lua, SQLite and musl. The function order, instruction and block counts and selection status matched. All 2,742 debug-object checksums and both output streams matched within each paired round.

| Input instructions | Default functions | Default change | All-pass functions | All-pass change |
| --- | ---: | ---: | ---: | ---: |
| 1–31 | 2,515 | -0.152% | 2,658 | -0.581% |
| 32–127 | 1,994 | +0.856% | 2,134 | +0.796% |
| 128–511 | 1,495 | +1.095% | 1,346 | +1.031% |
| 512–2,047 | 436 | +0.344% | 336 | +0.355% |
| 2,048–8,191 | 72 | +0.033% | 38 | +0.036% |
| 8,192+ | 6 | -0.598% | 6 | -0.730% |
| All | 6,518 | +0.420% | 6,518 | +0.516% |

[Native paired measurements and commands](supported-functions.tar.xz)

## Production selection by function size with ABI-specific calls

Five alternating paired rounds ran single-lane Tier 1 compilation on the locked 9700X. Each measurement brackets verified instruction selection on a production function. For each size band, the table gives the median paired ratio of summed TSC ticks across Lua, SQLite and musl. The function order, instruction and block counts and selection status matched. All 2,742 debug-object checksums and both output streams matched within each paired round.

| Input instructions | Default functions | Default change | All-pass functions | All-pass change |
| --- | ---: | ---: | ---: | ---: |
| 1–31 | 2,515 | +1.474% | 2,658 | +1.173% |
| 32–127 | 1,994 | +0.285% | 2,134 | +0.944% |
| 128–511 | 1,495 | +0.256% | 1,346 | +0.597% |
| 512–2,047 | 436 | +0.038% | 336 | +0.177% |
| 2,048–8,191 | 72 | -0.046% | 38 | -0.041% |
| 8,192+ | 6 | -0.080% | 6 | -0.083% |
| All | 6,518 | +0.362% | 6,518 | +0.387% |

[Native paired measurements and commands](calls-functions.tar.xz)

## Production selection by function size with conversions

Five alternating paired rounds ran single-lane Tier 1 compilation on the locked 9700X. Each measurement brackets verified instruction selection on a production function. For each size band, the table gives the median paired ratio of summed TSC ticks across Lua, SQLite and musl. The function order, instruction and block counts and selection status matched. All 2,742 debug-object checksums and both output streams matched within each paired round.

| Input instructions | Default functions | Default change | All-pass functions | All-pass change |
| --- | ---: | ---: | ---: | ---: |
| 1–31 | 2,515 | -1.347% | 2,658 | -0.896% |
| 32–127 | 1,994 | -0.143% | 2,134 | +0.308% |
| 128–511 | 1,495 | +0.530% | 1,346 | +0.746% |
| 512–2,047 | 436 | +0.544% | 336 | +0.667% |
| 2,048–8,191 | 72 | +0.457% | 38 | +0.361% |
| 8,192+ | 6 | +0.436% | 6 | +0.450% |
| All | 6,518 | +0.295% | 6,518 | +0.456% |

[Native paired measurements and commands](converts-functions.tar.xz)

## Source selection with signed load and floating-point productions

The production `benchmark-tier1-select-source` command ran on Lua, SQLite and musl with the Release compilers on the 9700X. Each ratio divides the candidate’s measurement per IR instruction by the parent’s, then takes the median of three paired rounds. Both compiled the same set of functions. The bottom-up rewrite checks reported zero mismatches and zero uncovered nodes.

| Corpus | Selected functions | Instructions | Wall time | Core cycles | Retired instructions |
| --- | ---: | ---: | ---: | ---: | ---: |
| lua | 1,096 | 97,441 | 0.9857 | 0.9859 | 0.9826 |
| sqlite | 2,666 | 448,699 | 0.9867 | 0.9867 | 0.9920 |
| musl | 2,756 | 235,335 | 0.9897 | 0.9897 | 0.9881 |

[Inputs, native commands and all paired samples](signloads-source-selection.tar.xz)

## End-to-end compilation with floating-point load and binary rules

Each cell compares five paired rounds of three ordinary compiler processes on the locked 9700X. The table gives the median change in user cycles for a single-lane Tier 1 debug build relative to the parent. All 2,742 objects, standard output and diagnostics matched.

| Corpus | Default passes | All passes |
| --- | ---: | ---: |
| lua | +0.052% | -0.078% |
| sqlite | +0.109% | +0.055% |
| musl | -0.058% | -0.081% |

[Native compiler runs, input commands and object manifests](compile-float.tar.xz)

## Signed widening loads

Sign extension can fold a single-use signed load into the machine instruction. The new production distinguishes a foldable load from a register input, including an address the selector walks and a memory barrier between the load and extension. Calls and terminators also bypass unused candidate-slot initialization. The baked grammar has 1,031 states, 220 rules and 38,792 entries.

| Passes | Corpus | Visited nodes | Parent maximal munch | Floating-point revision | Signed-load revision |
| --- | --- | ---: | ---: | ---: | ---: |
| default | lua | 77,839 | 30,699 | 2,145 | 1,249 |
| default | sqlite | 323,431 | 115,581 | 10,917 | 4,952 |
| default | musl | 114,754 | 55,897 | 7,667 | 6,126 |
| all | lua | 76,245 | 30,433 | 2,696 | 1,804 |
| all | sqlite | 306,076 | 110,195 | 12,415 | 7,191 |
| all | musl | 107,878 | 53,511 | 7,615 | 6,212 |

Across the six compilations the revision reduced maximal-munch visits from 396,316 to 27,534 (93.1%). All 1,006,223 complete candidate rule lists and chosen indices matched the parent in visit order. All 2,742 debug objects and both output streams matched. The compiler passed the 5,957-plan frozen digest, 1,530,046 selector checks and three Clang-backed pipeline seeds. The independent 16-node function caught all three signed-load faults. The original direct, conversion and floating-point fixtures caught their 13 injected faults. A further 251 verified repository IR inputs covered 7,362 nodes.

[Probe and production source, oracle inputs, native checks, full candidate traces and object manifests](signed-widening-loads.tar.xz)

## Synthetic instruction widths with conversions

The production benchmark generated each shape at fifteen step counts on the locked Ryzen 7 9700X. The table gives the median of three paired changes in TSC ticks per IR instruction. Instruction counts, output records and bytes, spill and reload counts and both reported memory peaks matched in every pair. The candidate met the parent in 28 of 45 selection cells and 17 of 45 complete cells.

| Requested steps | chain selection | chain complete | pressure selection | pressure complete | wide selection | wide complete |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 1 | -0.867% | -0.381% | +0.460% | +1.764% | -3.517% | +0.453% |
| 2 | -0.779% | -0.277% | -2.358% | +1.466% | -3.144% | +1.454% |
| 7 | -0.832% | +0.781% | -0.153% | +0.782% | -3.160% | -1.195% |
| 15 | -1.235% | +0.449% | +0.587% | +0.077% | -2.682% | -0.546% |
| 16 | -0.845% | +1.843% | +0.507% | +1.601% | +1.294% | -0.187% |
| 17 | -1.147% | +1.654% | -0.455% | +0.091% | -3.657% | -0.421% |
| 31 | -1.171% | +0.101% | +2.522% | +0.307% | -3.760% | -0.113% |
| 32 | -0.752% | +4.434% | +1.818% | +1.361% | -3.088% | +3.928% |
| 63 | -0.842% | -0.511% | +1.859% | +0.236% | -0.572% | +1.137% |
| 64 | -1.385% | +0.130% | +1.878% | -0.040% | -1.009% | +2.365% |
| 127 | -1.576% | -0.579% | +1.311% | -0.919% | -1.070% | +0.285% |
| 256 | -1.507% | -1.360% | +2.375% | +0.526% | -0.450% | +0.386% |
| 1024 | -0.230% | -1.121% | +2.291% | +1.300% | +0.799% | +2.958% |
| 2048 | +0.749% | -1.380% | +2.038% | -0.243% | +1.195% | +0.564% |
| 8192 | -1.336% | -2.777% | +0.648% | -0.748% | +1.310% | +0.579% |

[Native paired measurements and commands](converts-widths.tar.xz)

## Long double operations

The selector now classifies x87 operations from the result and operand types in each vector of IR instructions. Long double phis use the existing direct phi production. The baked grammar has 1,032 states, 221 rules and 38,823 entries.

| Passes | Corpus | Visited nodes | Signed-load maximal munch | Long double maximal munch |
| --- | --- | ---: | ---: | ---: |
| default | lua | 77,839 | 1,249 | 1,249 |
| default | sqlite | 323,431 | 4,952 | 4,952 |
| default | musl | 114,754 | 6,126 | 1,824 |
| all | lua | 76,245 | 1,804 | 1,804 |
| all | sqlite | 306,076 | 7,191 | 7,191 |
| all | musl | 107,878 | 6,212 | 2,696 |

The number of maximal-munch visits fell from 396,316 on the original build to 19,716 (95.0% fewer). All 1,006,223 candidate rule lists and chosen indices matched in visit order. All 2,742 debug objects and both output streams matched. The native suite passed the 5,957-plan frozen digest, 1,530,046 selector checks, and three Clang-backed pipeline seeds. A separate 21-node function required 17 x87 classifications. Changing the rule action or kind caused 17 mismatches. Dropping the extended-precision load from that class failed the count independently. The 251 verified repository IR inputs covered 7,362 nodes. These counts measure grammar coverage and correctness. Timing results have their own tables.

[Source, fixtures, faults, native logs, candidate traces and object manifests](long-double-productions.tar.xz)

## Source selection with x87 productions

The production `benchmark-tier1-select-source` command ran on Lua, SQLite and musl with the Release compilers on the 9700X. Each ratio divides the candidate’s measurement per IR instruction by the parent’s, then takes the median of three paired rounds. Both compiled the same set of functions. The bottom-up rewrite checks reported zero mismatches and zero uncovered nodes.

| Corpus | Selected functions | Instructions | Wall time | Core cycles | Retired instructions |
| --- | ---: | ---: | ---: | ---: | ---: |
| lua | 1,096 | 97,441 | 0.9885 | 0.9886 | 0.9831 |
| sqlite | 2,666 | 448,699 | 0.9844 | 0.9843 | 0.9925 |
| musl | 2,756 | 235,335 | 0.9901 | 0.9899 | 0.9870 |

[Inputs, native commands and all paired samples](extended-source-selection.tar.xz)

## Source selection with deferred candidate costs

The production `benchmark-tier1-select-source` command ran on Lua, SQLite and musl with the Release compilers on the 9700X. Each ratio divides the candidate’s measurement per IR instruction by the parent’s, then takes the median of three paired rounds. Both compiled the same set of functions. The bottom-up rewrite checks reported zero mismatches and zero uncovered nodes.

| Corpus | Selected functions | Instructions | Wall time | Core cycles | Retired instructions |
| --- | ---: | ---: | ---: | ---: | ---: |
| lua | 1,096 | 97,441 | 0.9849 | 0.9852 | 0.9874 |
| sqlite | 2,666 | 448,699 | 0.9880 | 0.9883 | 0.9960 |
| musl | 2,756 | 235,335 | 0.9902 | 0.9897 | 0.9937 |

[Inputs, native commands and all paired samples](chosen-source-selection.tar.xz)

## Complete selector plans with deferred costs

The default selector canonicalizes operands and computes subtree costs after choosing a pattern. The explicitly costed selector still prices every candidate and reuses the winning pattern. The parent is `cc7d4ffb4` and the candidate is `59c73da8a`. Each compiler wrote all semantic fields of every returned plan to a binary stream in function order. The encoder includes error status, estimates, workspace size, symbol access, pattern payloads, per-node costs, covered flags and effective uses. Each native pair passed byte comparison. The independent reader verified both native hashes, every record boundary and each final effective-use offset.

| Passes | Workload | Successful plans | Plan nodes | Effective uses | Identical bytes |
| --- | --- | ---: | ---: | ---: | ---: |
| default | lua | 1,095 | 183,343 | 69,703 | 11,244,889 |
| default | sqlite | 2,668 | 909,955 | 291,259 | 66,046,641 |
| default | musl | 2,755 | 232,741 | 91,733 | 15,035,978 |
| all | lua | 1,095 | 147,713 | 73,185 | 9,299,167 |
| all | sqlite | 2,668 | 704,953 | 293,285 | 54,779,635 |
| all | musl | 2,755 | 185,754 | 93,549 | 12,458,957 |

The six runs produced 13,036 successful plans, covering 2,364,459 nodes and 912,714 effective uses. Both builds produced the same 2,742 debug objects, stdout and diagnostics. The candidate and choice census recorded 1,006,223 equivalent visits, of which 19,716 used maximal munch on the candidate. The native frozen digest and 1,530,046 selector checks passed, as did the mask, liveness and emitter suites and three Clang-backed pipeline seeds. These source workloads exercised successful plan construction. Failure cases have separate coverage in the selector suite.

[Native streams, object manifests, selection records, probe and verification scripts](deferred-cost-complete-plans.tar.xz)

## Signed multiplication in the selector grammar

The grammar covers bounded signed products in register and immediate forms. It also covers narrow results, floating-point casts, conditional branches and nonconstant divisors. Labeling uses the grammar’s child count and handles terminals directly. The fixed multiply regression checks both folded operand forms, wrapping arithmetic and a shared result. Forcing the ordinary extension broke two assertions.

Compiler `911951a27` reproduced all 168,865,267 returned plan bytes and all 2,742 debug objects and diagnostic streams from `cc7d4ffb4`. Across 1,006,223 candidate lists the candidates kept the same order and the winner stayed the same. The original maximal-munch pass handled 396,316 of these visits. The deferred-cost baseline handled 19,716 and this revision handled 11,342. All three Clang-backed pipeline seeds passed.

| Optimization passes | Corpus | Plans | Identical plan bytes | Candidate lists | Maximal-munch visits |
| --- | --- | ---: | ---: | ---: | ---: |
| default | lua | 1,095 | 11,244,889 | 77,839 | 796 |
| default | sqlite | 2,668 | 66,046,641 | 323,431 | 3,024 |
| default | musl | 2,755 | 15,035,978 | 114,754 | 1,398 |
| all | lua | 1,095 | 9,299,167 | 76,245 | 1,035 |
| all | sqlite | 2,668 | 54,779,635 | 306,076 | 3,352 |
| all | musl | 2,755 | 12,458,957 | 107,878 | 1,737 |

The archived native streams from the deferred-cost comparison reproduce the parent side. This archive supplies the new per-corpus byte counts and hashes, object and diagnostic manifests, candidate lists, source, native checks and mutation results.

[Native results and verification scripts](product-selector-productions.tar.xz)

## Signed bitwise operations and chained extensions in the selector grammar

The grammar covers signed widening of I32 bitwise operations, arithmetic shifts, negation, nested extensions including folded loads, and a truncation followed by an extension. The regression checks seven node positions and the effect of shared uses. Four deliberate changes to coverage, bitwise selection, chaining and projection failed the fixture.

Compiler `5b1a0b681` reproduced all 168,865,267 returned plan bytes and all 2,742 debug objects and diagnostic streams from `cc7d4ffb4`. Across 1,006,223 candidate lists the candidates kept the same order and the winner stayed the same. The original maximal-munch pass handled 396,316 of these visits. The deferred-cost baseline handled 19,716 and this revision handled 8,766. All three Clang-backed pipeline seeds passed.

| Optimization passes | Corpus | Plans | Identical plan bytes | Candidate lists | Maximal-munch visits |
| --- | --- | ---: | ---: | ---: | ---: |
| default | lua | 1,095 | 11,244,889 | 77,839 | 500 |
| default | sqlite | 2,668 | 66,046,641 | 323,431 | 2,304 |
| default | musl | 2,755 | 15,035,978 | 114,754 | 1,124 |
| all | lua | 1,095 | 9,299,167 | 76,245 | 735 |
| all | sqlite | 2,668 | 54,779,635 | 306,076 | 2,636 |
| all | musl | 2,755 | 12,458,957 | 107,878 | 1,467 |

The archived native streams from the deferred-cost comparison reproduce the parent side. This archive supplies the new per-corpus byte counts and hashes, object and diagnostic manifests, candidate lists, source, native checks and mutation results.

[Native results and verification scripts](widen-selector-productions.tar.xz)

## End-to-end compilation with x87 productions

Each cell compares five paired rounds of three ordinary compiler processes on the locked 9700X. The table gives the median change in user cycles for a single-lane Tier 1 debug build relative to the parent. All 2,742 objects, standard output and diagnostics matched.

| Corpus | Default passes | All passes |
| --- | ---: | ---: |
| lua | +0.327% | +0.113% |
| sqlite | +0.208% | +0.064% |
| musl | +0.015% | +0.068% |

[Native compiler runs, input commands and object manifests](compile-extended.tar.xz)

## End-to-end compilation with deferred candidate costs

Each cell compares five paired rounds of three ordinary compiler processes on the locked 9700X. The table gives the median change in user cycles for a single-lane Tier 1 debug build relative to the parent. All 2,742 objects, standard output and diagnostics matched.

| Corpus | Default passes | All passes |
| --- | ---: | ---: |
| lua | +0.018% | -0.045% |
| sqlite | -0.035% | +0.064% |
| musl | +0.147% | +0.136% |

[Native compiler runs, input commands and object manifests](compile-chosen.tar.xz)

## Source selection with narrow results and signed multiply productions

The production `benchmark-tier1-select-source` command ran on Lua, SQLite and musl with the Release compilers on the 9700X. Each ratio divides the candidate’s measurement per IR instruction by the parent’s, then takes the median of three paired rounds. Both compiled the same set of functions. The bottom-up rewrite checks reported zero mismatches and zero uncovered nodes.

| Corpus | Selected functions | Instructions | Wall time | Core cycles | Retired instructions |
| --- | ---: | ---: | ---: | ---: | ---: |
| lua | 1,096 | 97,441 | 0.9916 | 0.9920 | 0.9907 |
| sqlite | 2,666 | 448,699 | 0.9969 | 0.9966 | 0.9997 |
| musl | 2,756 | 235,335 | 0.9977 | 0.9976 | 0.9970 |

[Inputs, native commands and all paired samples](product-source-selection.tar.xz)

## Source selection with signed bitwise and chained widening productions

The production `benchmark-tier1-select-source` command ran on Lua, SQLite and musl with the Release compilers on the 9700X. Each ratio divides the candidate’s measurement per IR instruction by the parent’s, then takes the median of three paired rounds. Both compiled the same set of functions. The bottom-up rewrite checks reported zero mismatches and zero uncovered nodes.

| Corpus | Selected functions | Instructions | Wall time | Core cycles | Retired instructions |
| --- | ---: | ---: | ---: | ---: | ---: |
| lua | 1,096 | 97,441 | 0.9872 | 0.9868 | 0.9917 |
| sqlite | 2,666 | 448,699 | 0.9902 | 0.9902 | 1.0007 |
| musl | 2,756 | 235,335 | 0.9911 | 0.9909 | 0.9980 |

[Inputs, native commands and all paired samples](widen-source-selection.tar.xz)

## Signed differences, constant division and floating blends

The grammar admits bounded sums, register and immediate differences, constant divisors and floating-point conditional blends. For a bounded subtraction between registers, the scalar candidate builder emits SUB after the ordinary sign extension. An earlier grammar chose the ordinary extension in 29 SQLite plans. The revision checks the covered operands, operation and fold depth. Its permanent 20-node fixture also includes immediate, wrapping and shared differences. A deliberately dropped register subtraction reproduced the failure.

Compiler `41d82e282` reproduced all 168,865,267 returned plan bytes and all 2,742 debug objects and diagnostic streams from `cc7d4ffb4`. Across 1,006,223 candidate lists the candidates kept the same order and the winner stayed the same. The original maximal-munch pass handled 396,316 of these visits. The deferred-cost baseline handled 19,716 and this revision handled 2,231. All three Clang-backed pipeline seeds passed.

| Optimization passes | Corpus | Plans | Identical plan bytes | Candidate lists | Maximal-munch visits |
| --- | --- | ---: | ---: | ---: | ---: |
| default | lua | 1,095 | 11,244,889 | 77,839 | 66 |
| default | sqlite | 2,668 | 66,046,641 | 323,431 | 363 |
| default | musl | 2,755 | 15,035,978 | 114,754 | 462 |
| all | lua | 1,095 | 9,299,167 | 76,245 | 87 |
| all | sqlite | 2,668 | 54,779,635 | 306,076 | 559 |
| all | musl | 2,755 | 12,458,957 | 107,878 | 694 |

The archived native streams from the deferred-cost comparison reproduce the parent side. This archive supplies the new per-corpus byte counts and hashes, object and diagnostic manifests, candidate lists, source, native checks and mutation results.

[Native results and verification scripts](bounded-selector-productions.tar.xz)

## SIMD register loads and stores in the selector grammar

Vector transfers share the existing walked and plain memory productions with floating transfers. A vector load remains a register child for its consumer. Vector constants, undefined vectors and phi nodes use their sole candidate. Three widths and folded memory operands are exercised independently.

Compiler `435b5f812` reproduced all 168,865,267 returned plan bytes and all 2,742 debug objects and diagnostic streams from `cc7d4ffb4`. Across 1,006,223 candidate lists the candidates kept the same order and the winner stayed the same. The original maximal-munch pass handled 396,316 of these visits. The deferred-cost baseline handled 19,716 and this revision handled 941. All three Clang-backed pipeline seeds passed.

| Optimization passes | Corpus | Plans | Identical plan bytes | Candidate lists | Maximal-munch visits |
| --- | --- | ---: | ---: | ---: | ---: |
| default | lua | 1,095 | 11,244,889 | 77,839 | 54 |
| default | sqlite | 2,668 | 66,046,641 | 323,431 | 89 |
| default | musl | 2,755 | 15,035,978 | 114,754 | 198 |
| all | lua | 1,095 | 9,299,167 | 76,245 | 35 |
| all | sqlite | 2,668 | 54,779,635 | 306,076 | 275 |
| all | musl | 2,755 | 12,458,957 | 107,878 | 290 |

The archived native streams from the deferred-cost comparison reproduce the parent side. This archive supplies the new per-corpus byte counts and hashes, object and diagnostic manifests, candidate lists, source, native checks and mutation results.

[Native results and verification scripts](simdmemory-selector-productions.tar.xz)

## Source selection with bounded address and conversion productions

The production `benchmark-tier1-select-source` command ran on Lua, SQLite and musl with the Release compilers on the 9700X. Each ratio divides the candidate’s measurement per IR instruction by the parent’s, then takes the median of three paired rounds. Both compiled the same set of functions. The bottom-up rewrite checks reported zero mismatches and zero uncovered nodes.

| Corpus | Selected functions | Instructions | Wall time | Core cycles | Retired instructions |
| --- | ---: | ---: | ---: | ---: | ---: |
| lua | 1,096 | 97,441 | 0.9889 | 0.9887 | 0.9956 |
| sqlite | 2,666 | 448,699 | 0.9937 | 0.9938 | 1.0042 |
| musl | 2,756 | 235,335 | 0.9970 | 0.9968 | 1.0021 |

[Inputs, native commands and all paired samples](bounded-source-selection.tar.xz)

## Source selection with SIMD load and store productions

The production `benchmark-tier1-select-source` command ran on Lua, SQLite and musl with the Release compilers on the 9700X. Each ratio divides the candidate’s measurement per IR instruction by the parent’s, then takes the median of three paired rounds. Both compiled the same set of functions. The bottom-up rewrite checks reported zero mismatches and zero uncovered nodes.

| Corpus | Selected functions | Instructions | Wall time | Core cycles | Retired instructions |
| --- | ---: | ---: | ---: | ---: | ---: |
| lua | 1,096 | 97,441 | 0.9887 | 0.9880 | 0.9961 |
| sqlite | 2,666 | 448,699 | 0.9905 | 0.9909 | 1.0048 |
| musl | 2,756 | 235,335 | 0.9927 | 0.9926 | 1.0025 |

[Inputs, native commands and all paired samples](simdmemory-source-selection.tar.xz)

## End-to-end compilation with signed bitwise and chained widening productions

Each cell compares five paired rounds of three ordinary compiler processes on the locked 9700X. The table gives the median change in user cycles for a single-lane Tier 1 debug build relative to the parent. All 2,742 objects, standard output and diagnostics matched.

| Corpus | Default passes | All passes |
| --- | ---: | ---: |
| lua | +0.136% | -0.005% |
| sqlite | +0.120% | -0.054% |
| musl | +0.182% | +0.123% |

[Native compiler runs, input commands and object manifests](compile-widen.tar.xz)

## End-to-end compilation with bounded address and conversion productions

Each cell compares five paired rounds of three ordinary compiler processes on the locked 9700X. The table gives the median change in user cycles for a single-lane Tier 1 debug build relative to the parent. All 2,742 objects, standard output and diagnostics matched.

| Corpus | Default passes | All passes |
| --- | ---: | ---: |
| lua | -0.016% | +0.089% |
| sqlite | +0.022% | +0.112% |
| musl | +0.068% | +0.071% |

[Native compiler runs, input commands and object manifests](compile-bounded.tar.xz)

## End-to-end compilation with SIMD load and store productions

Each cell compares five paired rounds of three ordinary compiler processes on the locked 9700X. The table gives the median change in user cycles for a single-lane Tier 1 debug build relative to the parent. All 2,742 objects, standard output and diagnostics matched.

| Corpus | Default passes | All passes |
| --- | ---: | ---: |
| lua | +0.008% | +0.164% |
| sqlite | +0.110% | +0.146% |
| musl | +0.137% | +0.226% |

[Native compiler runs, input commands and object manifests](compile-simdmemory.tar.xz)

## Synthetic instruction widths with narrow results and signed multiply productions

The production benchmark generated each shape at fifteen step counts on the locked Ryzen 7 9700X. The table gives the median of three paired changes in TSC ticks per IR instruction. Instruction counts, output records and bytes, spill and reload counts and both reported memory peaks matched in every pair. The candidate met the parent in 45 of 45 selection cells and 43 of 45 complete cells.

| Requested steps | chain selection | chain complete | pressure selection | pressure complete | wide selection | wide complete |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 1 | -13.184% | -4.292% | -13.076% | -1.897% | -14.853% | -4.683% |
| 2 | -10.484% | -3.047% | -8.945% | -2.006% | -13.217% | -2.336% |
| 7 | -5.101% | -0.848% | -4.793% | -0.751% | -10.354% | -2.004% |
| 15 | -2.051% | +2.557% | -2.370% | -1.599% | -8.862% | -3.188% |
| 16 | -4.658% | -0.491% | -3.039% | -1.688% | -6.884% | -1.518% |
| 17 | -4.271% | +0.192% | -3.332% | -1.967% | -8.886% | -4.010% |
| 31 | -2.692% | -0.885% | -1.375% | -1.042% | -8.503% | -1.651% |
| 32 | -3.643% | -1.174% | -2.484% | -1.165% | -9.733% | -2.935% |
| 63 | -3.029% | -1.544% | -1.823% | -1.762% | -3.948% | -1.065% |
| 64 | -3.160% | -1.652% | -1.778% | -1.686% | -3.604% | -2.548% |
| 127 | -3.364% | -1.084% | -1.953% | -2.489% | -2.497% | -0.373% |
| 256 | -3.380% | -1.052% | -1.824% | -1.792% | -4.113% | -0.719% |
| 1024 | -2.347% | -1.664% | -1.774% | -1.316% | -3.358% | -1.032% |
| 2048 | -4.760% | -2.158% | -2.810% | -1.998% | -4.469% | -1.061% |
| 8192 | -3.013% | -1.668% | -2.039% | -0.923% | -3.172% | -0.630% |

[Native paired measurements and commands](product-widths.tar.xz)

## Synthetic instruction widths with signed bitwise and chained widening productions

The production benchmark generated each shape at fifteen step counts on the locked Ryzen 7 9700X. The table gives the median of three paired changes in TSC ticks per IR instruction. Instruction counts, output records and bytes, spill and reload counts and both reported memory peaks matched in every pair. The candidate met the parent in 45 of 45 selection cells and 41 of 45 complete cells.

| Requested steps | chain selection | chain complete | pressure selection | pressure complete | wide selection | wide complete |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 1 | -8.001% | -1.776% | -6.728% | -0.709% | -10.998% | -2.891% |
| 2 | -8.044% | -2.333% | -8.055% | -2.957% | -10.389% | -2.699% |
| 7 | -6.048% | -2.891% | -4.945% | -0.772% | -9.264% | -2.521% |
| 15 | -6.091% | -2.500% | -3.006% | -1.091% | -8.857% | -1.301% |
| 16 | -5.463% | -2.159% | -3.422% | -1.142% | -6.055% | -1.023% |
| 17 | -5.465% | -2.919% | -2.088% | -1.630% | -9.033% | -2.609% |
| 31 | -6.070% | -3.031% | -6.931% | -2.636% | -10.649% | -2.739% |
| 32 | -4.048% | -0.812% | -1.692% | -1.190% | -7.307% | -2.679% |
| 63 | -2.782% | -1.716% | -1.067% | -1.377% | -4.244% | +2.666% |
| 64 | -3.542% | -2.037% | -1.109% | -1.508% | -1.801% | -0.703% |
| 127 | -3.760% | -2.070% | -1.331% | -1.048% | -4.253% | +0.811% |
| 256 | -2.987% | -2.307% | -1.087% | -2.508% | -2.481% | -1.320% |
| 1024 | -3.490% | -1.663% | -1.402% | -0.969% | -3.218% | -1.491% |
| 2048 | -3.473% | +0.122% | -2.957% | -1.227% | -4.733% | +0.406% |
| 8192 | -4.738% | -2.377% | -2.457% | -1.333% | -2.246% | -2.995% |

[Native paired measurements and commands](widen-widths.tar.xz)

## Stack operations and arithmetic intrinsics in the selector grammar

The selector admits integer undefined values and supported integer intrinsics, variadic overflow stack addresses, dynamic and constant allocation sizes and stack restoration. A conditional branch may use the plain production when the comparison cannot fold. The stack allocation fixture exercises both alternatives. The corpus checks include rejected folds as well as the chosen plan.

Compiler `116104b95` reproduced all 168,865,267 returned plan bytes and all 2,742 debug objects and diagnostic streams from `cc7d4ffb4`. Across 1,006,223 candidate lists the candidates kept the same order and the winner stayed the same. The original maximal-munch pass handled 396,316 of these visits. The deferred-cost baseline handled 19,716 and this revision handled 391. All three Clang-backed pipeline seeds passed.

| Optimization passes | Corpus | Plans | Identical plan bytes | Candidate lists | Maximal-munch visits |
| --- | --- | ---: | ---: | ---: | ---: |
| default | lua | 1,095 | 11,244,889 | 77,839 | 0 |
| default | sqlite | 2,668 | 66,046,641 | 323,431 | 2 |
| default | musl | 2,755 | 15,035,978 | 114,754 | 3 |
| all | lua | 1,095 | 9,299,167 | 76,245 | 13 |
| all | sqlite | 2,668 | 54,779,635 | 306,076 | 174 |
| all | musl | 2,755 | 12,458,957 | 107,878 | 199 |

The archived native streams from the deferred-cost comparison reproduce the parent side. This archive supplies the new per-corpus byte counts and hashes, object and diagnostic manifests, candidate lists, source, native checks and mutation results.

[Native results and verification scripts](stackops-selector-productions.tar.xz)

## Synthetic instruction widths with bounded address and conversion productions

The production benchmark generated each shape at fifteen step counts on the locked Ryzen 7 9700X. The table gives the median of three paired changes in TSC ticks per IR instruction. Instruction counts, output records and bytes, spill and reload counts and both reported memory peaks matched in every pair. The candidate met the parent in 45 of 45 selection cells and 41 of 45 complete cells.

| Requested steps | chain selection | chain complete | pressure selection | pressure complete | wide selection | wide complete |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 1 | -7.614% | -0.373% | -7.307% | +0.394% | -10.924% | -1.901% |
| 2 | -7.621% | -1.247% | -6.991% | -1.214% | -10.554% | -0.683% |
| 7 | -4.366% | -2.596% | -2.763% | -1.753% | -9.491% | -1.849% |
| 15 | -3.600% | -1.315% | -2.272% | -1.690% | -8.781% | -1.880% |
| 16 | -4.146% | -1.462% | -3.037% | -1.338% | -9.464% | -1.269% |
| 17 | -3.280% | -0.211% | -2.366% | -0.104% | -9.426% | -1.773% |
| 31 | -3.254% | -1.680% | -2.292% | -1.723% | -9.288% | -2.862% |
| 32 | -3.883% | -1.164% | -1.746% | -1.669% | -9.778% | -2.276% |
| 63 | -3.304% | -1.487% | -1.890% | -0.762% | -3.974% | -0.499% |
| 64 | -3.059% | -2.400% | -1.911% | -2.475% | -5.240% | -2.038% |
| 127 | -3.793% | -1.585% | -1.807% | -0.613% | -4.346% | -0.734% |
| 256 | -6.713% | -1.122% | -2.048% | -1.352% | -4.843% | +0.191% |
| 1024 | -4.098% | -1.216% | -1.652% | -1.890% | -3.430% | +0.639% |
| 2048 | -4.411% | -1.887% | -2.421% | -1.971% | -5.212% | -1.487% |
| 8192 | -3.920% | -2.944% | -1.530% | -1.483% | -1.950% | +1.488% |

[Native paired measurements and commands](bounded-widths.tar.xz)

## Synthetic instruction widths with SIMD load and store productions

The production benchmark generated each shape at fifteen step counts on the locked Ryzen 7 9700X. The table gives the median of three paired changes in TSC ticks per IR instruction. Instruction counts, output records and bytes, spill and reload counts and both reported memory peaks matched in every pair. The candidate met the parent in 45 of 45 selection cells and 39 of 45 complete cells.

| Requested steps | chain selection | chain complete | pressure selection | pressure complete | wide selection | wide complete |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 1 | -7.824% | -0.341% | -7.475% | +0.884% | -10.611% | -0.428% |
| 2 | -7.788% | -0.876% | -5.641% | +0.655% | -10.303% | +0.801% |
| 7 | -3.036% | -0.558% | -4.083% | -0.919% | -8.212% | -1.455% |
| 15 | -3.659% | +0.420% | -3.145% | -0.882% | -10.509% | -1.537% |
| 16 | -3.840% | -1.141% | -3.450% | -0.688% | -9.899% | -2.612% |
| 17 | -3.832% | -0.079% | -3.100% | -1.860% | -10.708% | -2.764% |
| 31 | -3.808% | -0.295% | -2.664% | -1.169% | -10.221% | -1.338% |
| 32 | -5.264% | -1.424% | -3.023% | -1.120% | -10.793% | -2.959% |
| 63 | -3.969% | -1.050% | -2.394% | -1.081% | -6.507% | -0.225% |
| 64 | -4.020% | -2.355% | -2.521% | -4.086% | -5.050% | -1.189% |
| 127 | -4.648% | -0.651% | -2.726% | -1.787% | -5.465% | +0.856% |
| 256 | -6.320% | -3.384% | -2.543% | -1.228% | -5.919% | +0.679% |
| 1024 | -4.734% | -2.622% | -2.153% | -2.680% | -3.983% | -2.201% |
| 2048 | -4.724% | -2.574% | -3.500% | -2.155% | -4.668% | -2.633% |
| 8192 | -4.269% | -2.133% | -2.336% | -1.901% | -3.898% | -2.671% |

[Native paired measurements and commands](simdmemory-widths.tar.xz)

## Shifts whose count is defined in a later-numbered block

An integer shift has one selected candidate whether its count is a register or a constant. A later-numbered dominating block can supply a constant even when it is invisible as an earlier tree child. Taking the unique candidate removed 20 left-shift and 13 logical-right-shift fallbacks. The regression fixture also covers arithmetic right shift. All three shifts failed the previous grammar’s no-fallback test and passed with the change.

All 1,006,223 ordered candidate lists, chosen indices, 168,865,267 plan bytes and 2,742 debug objects and compiler streams matched. Of 391 remaining maximal-munch visits on the previous grammar, 358 remain. Whole compiler timing is relative to the original compiler with five paired rounds of three processes. Each row still used more cycles in that comparison.

| Passes | Input | Candidate lists | Fallbacks removed | Remaining | Compiler user cycles |
| --- | --- | ---: | ---: | ---: | ---: |
| default | lua | 77,839 | 0 | 0 | +0.228% |
| default | sqlite | 323,431 | 0 | 2 | +0.150% |
| default | musl | 114,754 | 2 | 1 | +0.103% |
| all | lua | 76,245 | 0 | 13 | +0.072% |
| all | sqlite | 306,076 | 11 | 163 | +0.044% |
| all | musl | 107,878 | 20 | 179 | +0.073% |

[Regression, native candidate streams, plan hashes, process counters and manifests](forward-constant-shift-productions.tar.xz)

## Materialized operands in the baked grammar

A 32-bit transition returns the subtree state and the selected root rule together. When a separately computed operand has no suitable subtree production, the generator can use its register while preserving the other operand's immediate or addressing form. The parent still sees the original subtree state. Packing both results saves one gather pass and four bytes of scratch per IR instruction. There are 1,046 states, 235 rules and 45,024 occupied 16-bit pool entries.

All ordered candidate lists, selected indices, complete plans, 2,742 debug objects and both compiler streams matched the previous production results. The original parent sent 396,316 of these visits to scalar maximal munch. The preceding PR revision sent 358.

| Passes | Source | Selection visits | Previous scalar visits | Current scalar visits | Returned plan bytes |
| --- | --- | ---: | ---: | ---: | ---: |
| default | lua | 77,839 | 0 | 0 | 11,244,889 |
| default | sqlite | 323,431 | 2 | 0 | 66,046,641 |
| default | musl | 114,754 | 1 | 0 | 15,035,978 |
| all | lua | 76,245 | 13 | 0 | 9,299,167 |
| all | sqlite | 306,076 | 163 | 0 | 54,779,635 |
| all | musl | 107,878 | 179 | 0 | 12,458,957 |

An independently compiled 16-node fixture exercised six scalar selections on the preceding PR revision. An intermediate implementation picked the second of four store patterns where the reference chose the fourth. The corrected implementation passed the fixture, the 1,530,055 selector checks, 12,272 parser checks and baked-table regeneration. A separate comparison enumerated every pair of child representers for each operator. The terminal production fix removes an invalid register rule caught by randomized grammar equations.

The synthetic measurements on the locked 9700X pair both executables on CPU 2 at 15 widths from 1 through 8,192 steps. Each ratio is the median of three alternating process pairs, measured in TSC ticks per IR instruction. The complete path includes liveness, allocation, frame layout and emitted bytes.

| Shape | Phase | At or below parent | Median ratio | Slowest ratio |
| --- | --- | ---: | ---: | ---: |
| chain | selection | 15/15 | 0.9491 | 0.9629 |
| chain | complete | 14/15 | 0.9743 | 1.0100 |
| wide | selection | 15/15 | 0.8909 | 0.9422 |
| wide | complete | 15/15 | 0.9600 | 0.9819 |
| pressure | selection | 15/15 | 0.9691 | 0.9805 |
| pressure | complete | 15/15 | 0.9777 | 0.9878 |

The C corpora do not cover the complete machine IR. The selector suite still exercised 346 scalar choices in 103,395 visits. The mask suite exercised 28,696 in 74,108 visits, including mask loads, stores, conversions, vector operations and folded comparisons. These counts exclude refusals without a valid machine pattern.

[Candidate records, per-size samples, test and mutation results, and reproduction sources](materialized-operands-and-roots.tar.xz)

## Selector cycles with materialized operands on complete projects

At `597701b83`, the production selector used fewer core cycles per instruction on all three projects. The table reports median paired cycle ratios over three locked runs, alternating the order of the two executables. On the same 9700X the plan capture reproduced all six byte streams against the frozen reference, all 2,742 object hashes and both compiler streams. Each of the three pipeline seeds passed 6,172 checks, including 1,088 native and 1,088 Clang reference executions.

| Project | Change in selector cycles per IR instruction |
| --- | ---: |
| lua | -2.947% |
| sqlite | -2.461% |
| musl | -2.072% |

[Source samples, checks and reproduction commands](materialized-operands-project-counters.tar.xz)

## Whole compiler with materialized operand rules

Compiler revision `597701b83`. Both executables enable Tier 1. The default and all-pass configurations exercise the complete compilation pipeline. All 2,742 debug objects, diagnostics and standard output matched the reference over both configurations. Each entry gives the change in user cycles on the locked Ryzen 9700X. Each of five paired rounds compared the median of three fresh compiler processes.

| Configuration | Lua | SQLite | musl |
| --- | ---: | ---: | ---: |
| default | +0.242% | +0.209% | +0.075% |
| all | +0.147% | +0.207% | -0.003% |

[Counter samples, output comparisons, tests and measurement scripts](whole-compiler-grammarroots.tar.xz)

## Mask, vector and register rules in the baked grammar

At `ed3057607`, the baked grammar selects mask and vector instructions, atomics, supported inline assembly results, register bitcasts and materialized indexed addresses. The before and after compilers produced identical ordered candidate lists and selected indices in each of the four independent suites. A refused node had no machine candidate on either revision.

| Suite | Selections attempted | Previous scalar choices | New scalar choices | Refused |
| --- | ---: | ---: | ---: | ---: |
| select | 103,395 | 346 | 0 | 137 |
| masks | 74,108 | 28,696 | 0 | 1 |
| emit | 109,600 | 289 | 0 | 5 |
| liveness | 6,711 | 0 | 0 | 0 |

An earlier implementation chose a plain mask operation over an equally sized folded vector compare. It failed 17 mask checks and emitted 72,199 records. The submitted rule restored the original 66,012 records. The Release selector passed 1,530,055 checks with its frozen 5,957-plan digest, the masks passed 211,096 checks including 1,280 native executions, and the emitter passed 261,143 checks. The IR parser passed 12,298 and liveness passed 19,016. The release ownership gate passed all 684 monitored paths. The immediately preceding grammar revision also passed 6,172 checks in each of three Clang-backed native pipeline seeds.

The independent all-node scan visited 7,396 nodes in 254 verified repository fixtures, 10,619 nodes in 2,179 verified generated operator/type combinations, and 84,046 nodes in 7,208 generated functions with extreme immediates, indexed addresses, fan-out and copy chains. All candidate orders, winners and refusals matched. The operator/type scan uncovered six previously unclaimed register bitcasts. The submitted grammar covered every successful selection in all three scans.

Two full runs of 725 C programs produced 140,942 and 140,024 candidate lists. The earlier grammar used scalar selection 209 times in each run. The submitted grammar used it zero times and reproduced every object, diagnostic, exit status and list. The three implicit-int programs that require GNU89 also produced matching objects in that dialect. Across Lua, SQLite and musl in default and all-pass Tier 1 configurations, all 1,006,223 candidate lists, 168,865,267 returned plan bytes, 2,742 debug objects and both streams matched. The fallback remains available for unverified cases.

[Counter samples, output comparisons, tests and measurement scripts](mask-vector-and-register-rules.tar.xz)

## Precomputing the block in which an operand is visible

Each comparison used 15 widths from 1 to 8,192 steps for each of three IR shapes (chains, independent operations and register pressure). Each cell is the median of three paired native Release measurements on the locked 9700X. Complete includes labeling, selection, register allocation, frame layout, branch sizing and encoding. The tick counter is the timestamp counter. It measures elapsed ticks per IR instruction. The last column gives the largest candidate/reference tick ratio across all 45 cells.

| Representation | Phase | At or below reference, ticks | At or below reference, ns | Largest tick ratio |
| --- | --- | ---: | ---: | ---: |
| Before visibility precomputation | selection | 45/45 | 45/45 | 0.98036 |
| Before visibility precomputation | complete | 42/45 | 42/45 | 1.02172 |
| Reuse the packed IR column | selection | 45/45 | 45/45 | 0.97953 |
| Reuse the packed IR column | complete | 45/45 | 45/45 | 0.98811 |
| Reuse the right-child column | selection | 45/45 | 45/45 | 0.98463 |
| Reuse the right-child column | complete | 45/45 | 45/45 | 0.99097 |

The packed-word implementation reuses a scratch column after classification to record the blocks in which children are visible. Each parent then gathers one value for each operand. It reproduced every class, child-dependent rule, candidate and choice of the preceding version on 254 verified repository functions, 2,179 generated type combinations and 7,208 generated functions with address and operand boundaries. The permanent check independently verifies each operand from tree use counts, block ownership, constants and frame slots. It detected five deliberately incorrect visibility predicates. The native predecessor at ed3057607 also passed 6,172 pipeline checks, including 1,088 native and 1,088 Clang executions, in each of three seeds. Timings for complete compiler processes are reported separately.

[Counter samples, output comparisons, tests and measurement scripts](precompute-child-visibility.tar.xz)

## Complete project verification with precomputed child visibility

The submitted visibility change reproduced all 293,814 ordered selector, mask, emitter and liveness visits, including all 143 refusals. Each of the 1,006,223 project selections and 168,865,267 plan bytes matched across default and all-pass Tier 1 builds of Lua, SQLite and musl. All 2,742 debug objects and both streams matched. Every object, diagnostic, exit status and candidate list matched across two pass configurations on 725 C fixtures and three GNU89 fixtures. The selected grammar handled every successful choice in these runs.

[Counter samples, output comparisons, tests and measurement scripts](child-visibility-full-selection.tar.xz)

## Candidate choices after merging scaled-index LEA

The selector at `a04328993` includes the scaled-index LEA with displacement from #3709 on its main parent `5fec6ced5`. The fixture and generated IR comparison covered 18,089 verified functions and 173,869 nodes. This includes 8,448 functions varying integer width, scale, displacement, operand order and sharing. All candidate rule sequences and chosen indices matched. The main parent used maximal munch for 83,296 successful choices and the revised grammar used it for zero.

A second generator produced 10,500 verified functions with shared and chained arithmetic, signed and unsigned conversions, integer and floating-point operations, address folds, comparisons, and volatile and atomic loads and stores. Across 450,374 nodes, candidates and winners matched for every node. Successful maximal-munch choices fell from 169,195 to zero.

The integration passed 1,530,074 selector checks, the 5,957-plan digest `c8a46f4581d7ceb2`, the baked-table, mask, emitter, liveness and IR parser suites, and the Release ownership inventory for 684 paths. Both tested compilers used the actual parent and integrated selector sources and their matching cost tables.

[Counter samples, output comparisons, tests and measurement scripts](integrated-lea-selector-candidates.tar.xz)

## Control-flow comparisons and frozen selector choices

At `a04328993`, 10,800 additional typed control-flow functions passed the IR verifier with their computed dominator trees. The six non-entry block permutations exercise definitions in later-numbered blocks, diamond and loop phis, shared loads, atomics and stores. Main and the new grammar agreed on every candidate list and selected index for 410,665 nodes. Main used maximal munch for 176,495 successful choices. The integrated grammar used it for zero. With the prior independent type and addressing generators, the comparisons cover 39,389 verified functions and 1,034,908 nodes, including 428,986 successful scalar choices on main.

The integrated compiler also reproduced every selected encoding, plan byte, debug object and diagnostic for default Tier 1 Lua (77,837 selection visits across 34 files) and SQLite (323,356 visits). These are captures of whole compiler processes on the Ryzen 7 9700X.

At each of 15 widths in each of three IR shapes, the following table compares the integrated PR with its main parent. Each cell uses the median of three paired Release experiments on the locked 9700X. The complete phase includes allocation and encoding. Wide, 2,048 steps had the largest complete-emission increase. Four complete cells exceeded the reference.

| Phase | Ticks at or below main | Nanoseconds at or below main | Largest tick ratio |
| --- | ---: | ---: | ---: |
| selection | 45/45 | 45/45 | 0.99506 |
| complete | 41/45 | 41/45 | 1.02084 |

A separate prototype removes the runtime fallback and the test-only maximal-munch cover. Its independent oracle freezes the ordered candidate kinds and winner at every node of the 99 repository IR fixtures (2,229 nodes), with an order-independent combination across files. The control passed. Always picking the first encoding, always picking the last, rejecting single-copy encodings, and swapping the first two candidates each failed the frozen check. The development Release compiler passed 1,522,947 selection checks, the existing digest of 5,957 plans, and the emitter, mask, liveness, baked-table and IR parser suites. The native width measurements above are for the integrated PR. The deletion prototype has its own measurement run.

[Counter samples, output comparisons, tests and measurement scripts](integrated-control-flow-and-frozen-choices.tar.xz)

## Whole-project selection and the scalar deletion across widths

The grammar at `a04328993` reproduced all 1,006,016 ordered candidate lists and chosen indices across Lua, SQLite and musl on its integrated parent. The parent used maximal munch 396,316 times. All successful selections on the PR used the grammar. All 168,864,439 bytes of selected plans, 2,742 debug objects, exit statuses and compiler streams matched. Each pair compiled from the same directory with one lane on the Ryzen 7 9700X.

| Tier 1 passes | Project | Selection visits | Parent scalar choices | Plan bytes compared | Debug objects |
| --- | --- | ---: | ---: | ---: | ---: |
| default | lua | 77,837 | 30,699 | 11,244,881 | 34 |
| default | sqlite | 323,356 | 115,581 | 66,046,341 | 1 |
| default | musl | 114,708 | 55,897 | 15,035,794 | 1,336 |
| all | lua | 76,243 | 30,433 | 9,299,159 | 34 |
| all | sqlite | 306,009 | 110,195 | 54,779,367 | 1 |
| all | musl | 107,863 | 53,511 | 12,458,897 | 1,336 |

A second executable removes the runtime maximal-munch selector and its test-only cover, with the frozen candidate-and-winner fixtures described above. The experiment interleaved the parent, the integrated PR and the deletion in three rounds at every width. Both selection and complete encoding were timed in each run. Each cell uses the median of three paired ratios relative to the parent.

| Compiler | Phase | At or below parent in TSC ticks | At or below parent in ns | Largest tick ratio (shape, width) |
| --- | --- | ---: | ---: | ---: |
| Integrated | selection | 45/45 | 45/45 | 0.99744 (wide, 127) |
| Integrated | complete | 40/45 | 40/45 | 1.03924 (wide, 64) |
| Grammar only | selection | 45/45 | 45/45 | 0.98304 (chain, 2,048) |
| Grammar only | complete | 41/45 | 41/45 | 1.02327 (wide, 2,048) |

The deleted selector used fewer ticks for selection at every measured size. Four sizes took longer through final encoding, the largest increase on the 2,048-step wide function. The full deletion is still experimental.

[Counter samples, output comparisons, tests and measurement scripts](integrated-projects-and-deletion-widths.tar.xz)

## Reusing working storage between selector passes

The grammar reuses allocations after their last read. The old depth and cursor storage holds node classes and packed IR words. The last-user array and pending-node stack hold child IDs. The plan lends its effective-use offsets to the labels until the last choice, and the consumed level offsets hold the built flags. The submitted change is `c2889f466`. The timed full-storage prototype differs from that commit in a comment and the name and const qualifier of the table-initialization Boolean.

Each of 270 tests binary-searched the exact scratch limit for successful selection, checked the last failing byte and first working byte, and required allocation failures to restore the output and scratch marks and preserve the caller’s plan. All successful plan digests matched the previous head. Peak scratch fell in every case by 316 to 516,412 bytes. The 8,192-step pressure case at an initial mark of 127 bytes fell from 1,500,296 to 983,884 bytes.

The locked 9700X ran the baseline, previous head and two storage arrangements in three paired rounds at 15 widths across three IR shapes. Both the numerator and denominator are the measured cost per IR instruction. Each cell uses the median of its three ratios.

| Compiler | Phase | At or below baseline in ticks | At or below baseline in ns | Median tick ratio | Largest tick ratio |
| --- | --- | ---: | ---: | ---: | ---: |
| Previous head | selection | 45/45 | 45/45 | 0.96018 | 0.98457 |
| Previous head | complete | 45/45 | 45/45 | 0.97759 | 0.99786 |
| Reuse three columns | selection | 14/45 | 14/45 | 1.01908 | 1.10050 |
| Reuse three columns | complete | 35/45 | 35/45 | 0.98156 | 1.01417 |
| Reuse all five allocations | selection | 45/45 | 45/45 | 0.93330 | 0.97057 |
| Reuse all five allocations | complete | 45/45 | 45/45 | 0.96240 | 0.99069 |

The full-storage prototype passed 1,530,074 selector checks and 261,143 emission checks. A separate build on main `953e6bd22` combines the storage change with the experimental deletion of maximal munch. Main and that build compiled the floating conditional fixture for three x86-64 targets under default and all Tier 1 passes. Across 11,413 visits, the ordered choices, 1,330,950 plan bytes, debug objects and compiler streams matched. Main used maximal munch for 5,455 of these choices. The combined build used the grammar for all of them. Each executable matched Clang across the rounding-mode cases, and the new-main optimizer passed 388,264 checks. The timings in the table use the compiler that still includes the scalar reference.

[Counter samples, output comparisons, tests and measurement scripts](reused-selector-storage.tar.xz)

## Checking the submitted and single-selector builds on six project configurations

Three compiler builds were compared independently with the original Tier 1 selector on default and all-pass Lua, SQLite and musl. The first was the submitted storage change at `c2889f466`. The second removed maximal munch and the branch-selectable test cover. The third combined those edits. Each reproduced all 1,006,016 ordered candidate lists and winners, 168,864,439 selected-plan bytes, 2,742 debug objects and the two compiler streams. The parent chose maximal munch 396,316 times across those same inputs. Every successful choice in the three candidate builds came from the grammar. The byte comparisons used the same compilation directory on both sides. Three pipeline seeds with the deletion each passed 1,088 native and 1,088 Clang executions.

The submitted compiler’s full executable code section matched the timed storage-reuse image, SHA-256 `26fac9eafd798d33af8b8f41ffc018b0ab947ec78dbb317bc04d6a220558739b`. A separate three-round test interleaved the original parent, prior grammar head and full deletion with reuse on 15 sizes of three IR shapes. All emitted sizes, spill counts and costs agreed. A second run repeated the comparison using the revised deletion and its updated oracles. Both single-selector builds still had individual losses.

| Compiler | Phase | At or below parent in ticks | At or below parent in ns | Median tick ratio | Largest tick ratio (shape, width) |
| --- | --- | ---: | ---: | ---: | ---: |
| Grammar with the fallback | selection | 45/45 | 45/45 | 0.95648 | 0.99546 (chain, 2,048) |
| Grammar with the fallback | complete | 42/45 | 42/45 | 0.97477 | 1.01021 (wide, 2,048) |
| Grammar alone, with storage reuse | selection | 41/45 | 41/45 | 0.95404 | 1.02122 (wide, 1,024) |
| Grammar alone, with storage reuse | complete | 43/45 | 43/45 | 0.97742 | 1.01877 (chain, 2,048) |
| Revised single-selector deletion | selection | 43/45 | 43/45 | 0.95542 | 1.00421 (wide, 1,024) |
| Revised single-selector deletion | complete | 43/45 | 43/45 | 0.98423 | 1.00752 (chain, 1) |

[Counter samples, output comparisons, tests and measurement scripts](three-build-selector-captures.tar.xz)

## Avoiding redundant writes in the single selector

Each build removes maximal munch and the test-only selectable cover. Each shape was measured at 15 widths, interleaved with the original compiler under the 9700X lock. Every row uses three measurements per size. All record counts, code sizes, costs, spills and scratch peaks reported by the benchmark matched the original. The columns count sizes at or below the original in timestamp-counter ticks and elapsed nanoseconds. The ratios use timestamp-counter ticks.

| Single-selector implementation | Selection ticks | Selection ns | Median | Largest | Complete ticks | Complete ns | Median | Largest |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Write each pattern once | 45/45 | 45/45 | 0.93682 | 0.97937 | 45/45 | 45/45 | 0.96805 | 0.99925 |
| Also skip the builder for an existing pattern | 45/45 | 45/45 | 0.93335 | 0.95359 | 45/45 | 45/45 | 0.96275 | 0.98941 |
| Finish uncovered patterns by packet | 45/45 | 45/45 | 0.93564 | 0.95873 | 44/45 | 44/45 | 0.96910 | 1.01630 |
| Seed phi operands during the operand walk | 45/45 | 45/45 | 0.93253 | 0.96183 | 44/45 | 44/45 | 0.96953 | 1.00294 |
| Classify barriers and roots together | 45/45 | 45/45 | 0.93226 | 0.97529 | 45/45 | 45/45 | 0.97261 | 0.99657 |
| Combine early phi operands with packet roots | 45/45 | 45/45 | 0.91894 | 0.95277 | 44/45 | 44/45 | 0.96633 | 1.00732 |
| Leave overwritten workspace columns uninitialized | 45/45 | 45/45 | 0.91086 | 0.94705 | 45/45 | 45/45 | 0.94963 | 0.98432 |
| Reserve scratch columns together | 45/45 | 45/45 | 0.90579 | 0.95943 | 44/45 | 44/45 | 0.95313 | 1.00843 |

Writing chosen patterns once and bypassing the builder for a node already visited removed 6.67% of median selection ticks and 3.73% through final emission. The scratch-write version removed 8.91% and 5.04%, respectively. Each reproduced 270 plan digests and exact scratch-capacity boundaries under two initial memory patterns. The packet-root variants also agreed with 77,975,040 independent checks of required nodes and memory-order barriers. Full project compilation and object comparisons are measured separately.

[Counter samples, output comparisons, tests and measurement scripts](single-selector-pattern-writes.tar.xz)

## The submitted single selector on complete project compilations

The selector in `f785c229b` removed maximal munch from the compiler and its test-only switch. Its executable code and read-only data matched the timed, uninstrumented Release build byte for byte. Separate instrumented builds captured the ordered candidates, winner, exact emitted plan and debug objects for Lua, SQLite and musl with the default and full Tier 1 pass pipelines. The comparison checked stdout, stderr and every object from the same working directory. Both the submitted algorithm and the alternative that also skips scratch writes reproduced every result. On these runs the parent called maximal munch 396,316 times. The two candidate builds had zero missing choices and zero refusals.

| Project configuration | Selected nodes | Prior maximal munch | Plan bytes | Objects |
| --- | ---: | ---: | ---: | ---: |
| default-lua | 77,837 | 30,699 | 11,244,881 | 34 |
| default-sqlite | 323,356 | 115,581 | 66,046,341 | 1 |
| default-musl | 114,708 | 55,897 | 15,035,794 | 1,336 |
| all-lua | 76,243 | 30,433 | 9,299,159 | 34 |
| all-sqlite | 306,009 | 110,195 | 54,779,367 | 1 |
| all-musl | 107,863 | 53,511 | 12,458,897 | 1,336 |

The submitted algorithm passed 1,522,947 native selector checks. The 99 IR fixtures had zero missing or uncovered candidates. Each of three pipeline seeds completed 1,088 native and 1,088 Clang executions with zero failures. Four deliberate changes to candidate choices were detected by the frozen regression tests.

[Counter samples, output comparisons, tests and measurement scripts](submitted-grammar-captures.tar.xz)

## Selector sizes with backend-owned choice checks

Commit `b0accd01e` keeps the ordered-choice signature in the backend test fixture. The Release ownership and runtime checks passed, four seeded selection faults were detected, and the six native component suites passed. For each of three seeds, 1,088 native and 1,088 Clang executions completed with zero failures. The 9700X timed 15 widths and three shapes in three rounds. A separate strict floating-loop CI fixture exposed missing productions for packed FMA and conversion; those operations are outside this size sweep.

| Phase | Measure | At or below parent | Median ratio | Largest ratio |
| --- | --- | ---: | ---: | ---: |
| selection | nanoseconds | 45/45 | 0.93435 | 0.96252 |
| selection | ticks | 45/45 | 0.93433 | 0.96252 |
| complete | nanoseconds | 45/45 | 0.96497 | 0.98834 |
| complete | ticks | 45/45 | 0.96497 | 0.98834 |

[Counter samples, output comparisons, tests and measurement scripts](backend-owned-selector-choices.tar.xz)

## Packed floating rules and the updated canonical IR

The packed FMA and conversion grammar at `ae7e3ea62` produced the same strict Tier 1 objects as its parent on x86-64, x86-64-v3 and x86-64-v4. Running all three programs matched Clang. The semantic-driver shard that found the missing productions passed 14,856 checks on the locked 9700X. Three native rounds covered 15 input widths and three shapes.

| Phase | Measure | At or below parent | Median ratio | Largest ratio |
| --- | --- | ---: | ---: | ---: |
| selection | nanoseconds | 45/45 | 0.94357 | 0.99855 |
| selection | ticks | 45/45 | 0.94356 | 0.99855 |
| complete | nanoseconds | 45/45 | 0.97169 | 0.99033 |
| complete | ticks | 45/45 | 0.97169 | 0.99033 |

After main changed its canonical loop-unrolling IR, the old and new selectors were traced again on the same source fixtures. Across 99 functions the two traces agree on all 2,225 nodes, candidate ordering and selected indices. The parent independently produced the new ordered-choice digest `e39649049c339976`. The previous fixture had 2,229 nodes and digest `6afd555f95f5ac26`. Commit `54acd005d` adopted the regenerated fixture. Locally the selector passed 1,522,947 checks, the checker-driver shard passed 14,856 checks, and the fixture detected all four deliberate mutations. The timing table above belongs to the packed-rule revision before the fixture update.

[Counter samples, output comparisons, tests and measurement scripts](packed-rules-and-current-ir.tar.xz)

## Debug objects and hosted checks on the corrected selector

The Release compiler at `54acd005dba586df115aada6a011c29f3c919601` and the parent `c1d531dc1` compiled Lua (34 files), SQLite (one amalgamation) and musl (1,336 files) with debug information and one lane. The default Tier 1 passes and `--tier1-passes=+all` each produced 1,371 identical objects and identical standard output and error, including warnings. All 28 hosted jobs selected for this change passed, including the fresh, incremental, failed and switched build regression. These are output comparisons on the cloud host. The 9700X measures process performance independently.

[Counter samples, output comparisons, tests and measurement scripts](submitted-current-objects.tar.xz)

## Complete project plans after adding the packed floating rules

The native Release compiler at `ae7e3ea62`, which adds the two packed floating-point grammar rules, reproduced 1,006,016 ordered candidate lists and winning rule indices across Lua, SQLite and musl, with the default and all Tier 1 passes. The parent dispatched 396,316 of these through maximal munch. All three projects also matched on 168,864,439 bytes of instruction-selection plans, 2,742 debug objects and both compiler streams. The candidates and selection plans were captured in separate instrumented binaries. The uninstrumented compiler is used for timing.

[Counter samples, output comparisons, tests and measurement scripts](packed-fp-complete-plans.tar.xz)

## Per-size performance with the corrected canonical fixture

Commit `54acd005d` and its exact parent `c1d531dc1` ran on the locked 9700X after incorporating the new canonical IR fixture. Each row covers 15 widths and three IR shapes. Ratios are medians of three paired runs at each size. Complete emission includes selection, liveness, allocation, frame planning, branch sizing and encoding.

| Phase | Unit | Cases at parity | Median ratio | Largest ratio |
| --- | --- | ---: | ---: | ---: |
| Selection | TSC ticks | 45/45 | 0.93615 | 0.96079 |
| Selection | Nanoseconds | 45/45 | 0.93615 | 0.96080 |
| Complete | TSC ticks | 45/45 | 0.97126 | 0.99674 |
| Complete | Nanoseconds | 45/45 | 0.97126 | 0.99674 |

The preceding packed-rule revision `ae7e3ea62` also finished six native suites. At each of three seeds the pipeline completed 1,088 native and 1,088 Clang executions with zero failures.

[Counter samples, output comparisons, tests and measurement scripts](submitted-selector-widths.tar.xz)

## Complete ordered choices on the submitted selector

The exact parent `c1d531dc1` and submitted selector `54acd005d` produced the same ordered candidates, winning indices and selection-plan bytes for every visited IR node. The candidate lists are compared in the instrumented compilers. Hashes and lengths cover the complete plans. Each pair of object manifests and compiler output streams matched. The old selector reached its scalar matcher 396,289 times. The replacement handled all of those visits in the grammar.

| Passes | Project | Choices | Previous scalar visits | Plan bytes | Objects |
| --- | --- | ---: | ---: | ---: | ---: |
| default | lua | 77,837 | 30,699 | 11,244,881 | 34 |
| default | sqlite | 323,356 | 115,581 | 66,046,341 | 1 |
| default | musl | 114,708 | 55,871 | 15,036,509 | 1,336 |
| all | lua | 76,243 | 30,433 | 9,299,159 | 34 |
| all | sqlite | 306,009 | 110,196 | 54,779,316 | 1 |
| all | musl | 107,875 | 53,509 | 12,460,094 | 1,336 |

[Counter samples, output comparisons, tests and measurement scripts](submitted-project-plans.tar.xz)

## Six complete native compilations and pipeline checks on the submitted selector

The exact parent `c1d531dc1` and the submitted selector `54acd005d` reproduced all 2,742 debug objects and both compiler streams. On the locked 9700X, each of three pipeline seeds passed all 6,172 checks with 1,088 native and 1,088 Clang executions. The checker-driver shard passed all 14,856 checks. The six native suites included 1,522,947 selector checks. Strict floating-point objects and external results matched at all three x86-64 targets.

Each timing cell gives the median paired change over five rounds of three complete compiler processes per build. The selector used fewer median user cycles on Lua and SQLite in both configurations. The two musl medians rose by 0.294% and 0.449%.

| Configuration | Project | User cycles | Retired instructions |
| --- | --- | ---: | ---: |
| default | lua | -0.109% | -0.037% |
| default | sqlite | -0.086% | +0.024% |
| default | musl | +0.294% | -0.021% |
| all | lua | -0.047% | -0.050% |
| all | sqlite | -0.105% | -0.016% |
| all | musl | +0.449% | -0.031% |

[Counter samples, output comparisons, tests and measurement scripts](exact-selector-complete-compilers.tar.xz)

## Validating each selected source function once

Commit `537f22c89` removes a duplicate selector invocation in the shared setup of two benchmark commands. Rebuilding their two-file corpus on both `54acd005d` and this revision gave identical summaries and diagnostic streams. All 22 functions were selected and all 789 nodes matched a grammar production. The certificate command reported 21 certified functions and one straight-line function, with identical instruction, edit, fact and location counts. Against main `c1d531dc1`, every one of the 2,742 debug objects and both compiler streams matched in six complete local builds across Lua, SQLite and musl. The selector and baked-table suites passed locally. The local pipeline harness reported the same three subprocess failures on both commits, including zero external Clang executions. The native pipeline results above apply to `54acd005d`. This archive contains correctness checks for the shared corpus setup.

[Counter samples, output comparisons, tests and measurement scripts](single-source-corpus-validation.tar.xz)

## Native Clang execution on the single-validation benchmark commit

The 9700X build of `537f22c89` passed all 6,172 pipeline checks for seed 789 with 1,088 native and 1,088 external Clang executions. The selector passed 1,522,947 checks and the baked tables reproduced exactly. Both shared-corpus commands agreed with `54acd005d` on their complete summaries and diagnostic streams, including all 789 grammar nodes and the program certificate counts. The local subprocess failures recorded in the preceding section did not recur on the native host.

[Counter samples, output comparisons, tests and measurement scripts](native-shared-corpus-tests.tar.xz)

## Selection and emission at fifteen sizes on the revised benchmark compiler

Revision `537f22c89` beat the main compiler in all 180 comparisons on the locked 9700X. Each stage ran on chain, wide and register-pressure functions at fifteen sizes from 1 to 8,192 steps, with three paired rounds. The median selection ratio was 0.93484 in cycles measured by the timestamp counter, and the full emission ratio was 0.97127. Every pair also agreed on instructions, machine records, code bytes, unknown costs, spill slots, stores, reloads and rematerializations.

| Stage | Measurement | At parity | Median revised / main | Largest ratio |
| --- | --- | ---: | ---: | ---: |
| Selection | TSC ticks | 45/45 | 0.934839 | 0.958553 |
| Selection | Nanoseconds | 45/45 | 0.934840 | 0.958545 |
| Complete | TSC ticks | 45/45 | 0.971274 | 0.998240 |
| Complete | Nanoseconds | 45/45 | 0.971278 | 0.998235 |

[Counter samples, output comparisons, tests and measurement scripts](single-validation-native-widths.tar.xz)

## Repeated complete musl builds with two labels per compiler

The five-round extraction for production revision `54acd005d` had found increases of 0.294% and 0.449% for musl in the two pass configurations. Seven further rounds registered each binary twice and ran three processes per label. Each row compares the mean of the two candidate label medians with the mean of the two parent label medians in each round, then takes the median across rounds. Median user cycles fell slightly in both configurations. The isolated selector on the subsequent benchmark-only change is measured separately.

| Configuration | Candidate cycles | Second parent label | Second candidate label | Candidate instructions |
| --- | ---: | ---: | ---: | ---: |
| Default | -0.093% | +0.038% | -0.009% | -0.019% |
| All passes | -0.106% | -0.063% | -0.000% | -0.031% |

[Counter samples, output comparisons, tests and measurement scripts](paired-musl-controls.tar.xz)

## Source selection across the complete musl corpus

The source-selector benchmark on commit `537f22c89` handled all 235,334 IR instructions in 2,756 functions across 1,336 musl files. The grammar matched 235,334 nodes compared with 184,644 on main. Both compilers reported zero mismatches or uncovered nodes. Three paired runs measured 1.548% fewer user cycles per IR instruction and 1.291% fewer retired instructions per IR instruction. Each measurement used a Release binary under the Ryzen 9700X exclusive lock.

| Round | Parent cycles/IR | Candidate cycles/IR | Parent instructions/IR | Candidate instructions/IR |
| --- | ---: | ---: | ---: | ---: |
| 1 | 383.67 | 379.01 | 982.54 | 969.86 |
| 2 | 383.78 | 377.84 | 982.54 | 969.86 |
| 3 | 387.59 | 377.58 | 982.54 | 969.86 |

[Counter samples, output comparisons, tests and measurement scripts](submitted-musl-selector.tar.xz)

## Six complete compiler workloads on the submitted selector

The submitted compiler at `537f22c89` used fewer median user cycles for all six project and pass configurations. Each of five paired rounds compared two labels per compiler and three fresh processes per label. The table uses the mean of each compiler’s two label medians within each round, then takes the median of the five paired ratios. Each compile emitted complete objects with debug information, at one lane. The previous source and pipeline checks cover the same compiler revision.

| Corpus | Tier 1 configuration | User cycles | Retired instructions | Second parent label | Second candidate label |
| --- | --- | ---: | ---: | ---: | ---: |
| Lua | Default | -0.286% | -0.037% | +0.198% | +0.097% |
| Lua | All passes | -0.213% | -0.050% | +0.115% | +0.060% |
| SQLite | Default | -0.224% | +0.024% | +0.048% | -0.087% |
| SQLite | All passes | -0.180% | -0.016% | -0.022% | -0.021% |
| musl | Default | -0.013% | -0.018% | +0.042% | +0.149% |
| musl | All passes | -0.078% | -0.031% | +0.129% | +0.178% |

[Counter samples, output comparisons, tests and measurement scripts](submitted-six-compiler-workloads.tar.xz)

## Sampled cycles across complete musl compilations

Twelve complete Tier 1 compilations sampled user cycles every 393,241 events under the 9700X lock. Each compared pair wrote identical objects for all 1,336 files and identical compiler streams in the same directory. All twelve profiles reported zero lost samples. The table counts symbol names beginning with `tier1_select_` or `tier1_burs_` in the flat report. Inlined work may be charged to its caller. Complete-process cycle ratios are reported separately in the preceding comparison.

| Configuration | Compiler | All samples | Named selector samples | Median share per profile |
| --- | --- | ---: | ---: | ---: |
| default | base | 38,673 | 1,455 | 3.874% |
| default | head | 38,831 | 1,485 | 3.744% |
| all | base | 42,730 | 1,416 | 3.293% |
| all | head | 42,977 | 1,399 | 3.216% |

[Counter samples, output comparisons, tests and measurement scripts](musl-whole-compiler-samples.tar.xz)
