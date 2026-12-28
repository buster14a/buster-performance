# Source positions across captured reads after #6644

The PR still has reviewed head `2702e2b9a6bc69fe68cee5521e3070c0fcb6c6a0`.
The new main `4760dd931d9d336ad1a56b89a08ddd9163f55aed`
contains #6602 and #6644. Git's clean merge of these commits has
tree `6071a27c037d36e6c05254ed472470892dce3110`. The following
checks compare that tree with this main on both Cloud and minipc.
The performance comparison uses the PR's actual merge base.

## Results per host

The driver, exit, whole diagnostic stream, successful object hash
and program output in [results.tsv](results.tsv) all matched within
each pair and across machines. The two tile settings also agreed.
Among 140 comparisons, 60 accepted cases gave identical objects.
All 120 executables in these pairs ran under a 256 KiB stack and
agreed with Clang and GCC. The remaining 80 comparisons gave exit
status 1, exactly the intended error with its location, and no
object. The four expected errors per size are in
[expected.txt](expected.txt). They were checked from the line
offsets and strings below independently of diffing the two drivers.

Both merged builds passed buster-wf --test and the errors fixture
with 2,786 negative and 619 positive cases. Cloud also passed the
122 table cases, the preamble suite including the new used-attribute
batch and the B1 suite with #6602's added retry points for field loads.

## Reproduce

Build the [vector drivers](../../). Compile the generator with
`clang -std=c17 -O2 line.c -o gen`. Run
`./gen "$n" "$mode" > "line-$n-$mode.c"` for n in 1023, 1024, 1025,
4096 and 12000, and each mode below. This crosses the former limit
on the number of source positions stored for expansions of `__LINE__`.
The repeated body alternates direct and macro uses. Two additional
static inline functions marked used surround it.

| Mode | What follows the line fold | Expected result |
| ---: | --- | --- |
| 0 | A list reached once and a list reached again | Compare the three numbers printed by main |
| 1 | The same, then an asm statement | Same check through fallback |
| 2 | For with VLA, a loop and a jump out | Same check through fallback |
| 3 | Goto into that for | Error at n + 12, jump into the scope of a variably modified declaration |
| 4 | Switch entry past a VLA | Same error at n + 12 |
| 5 | Second definition of done | Redefinition of label at n + 11 |
| 6 | Computed jump leaving a VLA | Unsupported computed goto at n + 16 |

Pass each relative file name to each driver with -std=gnu17 -w -c,
then add --tile-target 16 for a second run. For buster-opt always
add --wf-opt -O2 --opt-verify --opt-report. Save stdout and stderr
together. Compare the whole file and any successful object with cmp.
For accepted units link with clang, then run each executable and
compare stdout with Clang and GCC builds using -std=gnu17 -w -O0.
The hash of an empty file in the log column means no output.
