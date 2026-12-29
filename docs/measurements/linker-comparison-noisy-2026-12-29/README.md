# The linker comparison with 2% for its noisy rows

`wf_bench --linker` ([guide](https://github.com/buster14a/buster/blob/main/docs/commands/linker-comparison.md)) took 41 minutes of the 9700X for one change. On
2026-12-29 between 08:00 and 12:00 UTC linker comparisons had at least 36% of the machine. Three ways to make it shorter were tried here.

| | Machine time | What it costs |
| --- | ---: | --- |
| As it was | 41 min | |
| A look after 3 holds too (`before-look-at-3.txt`) | 37 min | A head 1% slower passes a row in 1.4% and not 1.2% |
| Only the rows that a change can affect (`changed-functions.txt`) | the same | |
| **2% for each of the 18 noisy rows, 1% for their mean (`new.txt`)** | **22 min** | **1% in a single noisy row passes in 87%, 1.5% in 37%, 2% in 0.9%** |

## Only the rows that a change can affect

`changed-functions.txt` has what [`same-code`](https://github.com/buster14a/buster/blob/main/docs/commands/same-code.md) says of `buster-ld` before and after the last seven
merged changes to the linker. `ran.c` runs a program with a breakpoint at the entry of each function, which is taken away when it's hit, and lists
those that were hit: 289 to 353 of about 2,030 for a small link and for SQLite. `match.py` compares the two. Each of the seven changes, also those for linker scripts, `-r`
or section GC, changed a function that all or all but one of five links run. So next to nothing could be left out.

## The noisy rows

`sim.c` is [the earlier simulator](../linker-comparison-faster-2026-12-28/README.md) with the new rule, and draws from the same samples. It's built against the
tool's sources of buster's branch `claude/affectionate-einstein-nzb9qx`, December 29 (`clang -O2 -march=native -I src/buster/tools/dev sim.c -lm`), and run as
`sim pool.txt DRAWS 5,8,11,14,17,20 5 5 5 4 v`. `new.txt` has 2,500 comparisons for each row, a head that is 0, 1, 2 and 3% slower, although its lines name
other numbers: *1% passes* is 1%, *1.5%* is 2%, *2%* is 3%, and *found* is over the limit at 2 and at 3%. In `new-15-175-25.txt` (400) they are 1.5, 1.75 and 2.5%, and in
`new-over-1-15.txt` (500) 1.5, 1 and 1.5%. `classes.py` takes the means over the 17 rows with 1% and the 18 noisy ones.

The last line has the mean of the noisy rows, from each draw's first five holds. Its interval reaches 0.44% to each side. If all of them are 1% slower it
never passes in 2,500 draws, at 0.75% in 5.8% and at 0.5% in 68%. Two equal builds always pass.

`equal-by-the-new-rules.txt` is what the new report says of the one real comparison of two equal builds, whose samples were taken by the old rules.

What the draws leave out: each row's holds are drawn by themselves, so what a hold does to all rows isn't in them. The interval of the mean has it.

## Rows of one hold

The mean's second interval takes each of the first five passes over the rows for a sample. `cells.c` prints the log ratio of each cell of the real comparison of two equal
builds (`cells-equal.txt`), whose `run.log` says in which hold each was timed. Each of its passes had four holds of its own. Rows of one hold had no more in common than
by chance: the squared mean of their normalised differences is 0.83, and 0.85 [0.48, 1.29] if each row's cells are dealt to its holds at random (4,000 times, p = 0.51).

With cells of 5 s some holds end one pass and begin the next. `straddle.py` makes up comparisons in which a hold favours one build in all of its rows (`straddle.txt`). A head that
is 1% slower then passes in 1.3% to 1.5%, whether holds straddle passes or not, by this interval alone.

The numbers above are from the first version of the pull request (`29247b6e28`). The second changes nothing in them: it refuses a row without a number.

## Two runs on the 9700X

Two equal linkers (`main` at `4e00ea1a9a` and a commit that changes only this tool), ten rows, eight of them noisy, on 2026-12-29.

| | Cells | Machine | Mean of the eight |
| --- | ---: | ---: | ---: |
| Simulated | 56 | 353 s | |
| First run (`real/first.txt`), stopped | more than 80 | | 0.9988 [0.9946, 1.0033] after 68 cells |
| Second run (`real/second.md`) | 59 | 365 s in 14 holds | 0.9996 [0.9949, 1.0050] |

The first one had a fault: what plans the holds judged the noisy rows by 1%, although the report had their 2%. The simulator sets the limit of a row itself, so it couldn't
show that. The second one has the fix (`5045cac7b5`).
