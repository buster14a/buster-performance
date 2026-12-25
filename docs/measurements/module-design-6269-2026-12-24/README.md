# The design of buster's modules: lists and proofs (#6269)

The evidence behind [`docs/modules.md`](https://github.com/buster14a/buster/blob/main/docs/modules.md) in `buster14a/buster`, of
December 25, 2026 (this directory's first version is of the day before, on an older `main`). The design says which modules there will be, what each has and may use, and which definitions change their
file. `tools/ci/modules.c` there checks it, by the table `tools/ci/modules.txt`.

**The tree** is `main` at `465eeffff` with the design's table and tool (`results/tree.txt` has the revision and the hashes of both). The check ran with
clang 23.1.4's library, which the repository pins. The trial's builds are Ubuntu clang 23.1.8's, on a container with 4 CPUs. No
time here is a measurement of buster.

## Lists

| File | Has |
| --- | --- |
| `lists/names.md` | Every name of a module that another one uses, by module, kind and file, with its users and the programs. 7,106 names |
| `lists/summary.md` | How many of each kind each module offers, and to whom |
| `lists/state.txt` | Each field of the shared structures, with its owner, the modules that write it and those that read it |
| `lists/circles.txt` | The 209 uses against the order, each under its reason, as the table lists them |
| `lists/circles-as-is.txt` | The same if no definition changes its file: 244 circles instead of 18 |
| `lists/circles-headers-only.txt` | The same if only what stands in headers moves between them: 175 circles |

`modules uses` prints all 16,918 uses. They are 2.4 MB and not here.

## Results

| File | Has |
| --- | --- |
| `results/check.txt`, `results/time.txt` | The check: 0 problems, in 4.2 s |
| `results/self-test.txt` | 289 cases on the small program in `tests/ci/modules` |
| `results/planted-faults.txt` | 166 faults, planted in the tool one at a time by `planted-faults.py`. The self-test finds all but `equal is later`, which changes nothing: a module's own names never get to that comparison |
| `results/plant.txt` | 1,807 forbidden and 2,208 permitted uses, planted in memory into the real files of ten programs, two of each kind for each module. Every forbidden one is found, and nothing else. 16 uses swapped for others, all found |
| `results/oracle.txt` | 966 names renamed where they are defined, one at a time. Clang's errors stand at the uses that the tool has listed. A use without an error has one of the explanations that `modules_rename` in the tool names |
| `results/trial.txt` | The trial below |

## The trial

**What the programs made of modules did:** 816 units give the same object as today's program does, 258 are refused by both with the same
messages, and none differs, for `buster-wf-cc` and for `buster-wf-opt` at `-O2` and at `-O0`. `wf_cxx_check` has no failure in its four
groups, and `buster-ld` passes the suites of its clients and its daemon (2,094 checks, 0 failures).

`trial/make.py` and `trial/emit.py` write the modules' headers and files from today's code by the table, `compile.sh` compiles each
file alone, `unity.py` writes the file of the one-file build, and `samecode.sh` compares its machine code with today's by
`same-code text --strict`. `objects.sh` compiles 1,074 units with both and compares objects, messages and exit status. `final.sh`
runs everything. `/work` stands for the directories that were used.

| Program | Files | One-file build against today's |
| --- | ---: | --- |
| `buster-wf-cc` | 55 | the same code: 1,441 functions, 1,497 other pieces |
| `buster-wf-opt` | 70 | the same code: 2,133 functions, 2,205 other pieces |
| `buster-wf-cxx` | 55 | the same code: 1,346 functions, 2,925 other pieces |
| `buster-ld` | 33 | the same code: 432 functions, 977 other pieces |
| `buster-wf` | 54 | not compared: its main file is a test program that includes the engine |

**What the scripts know by themselves,** and a tool for the real steps has to know too:

- Clang's `internal_linkage` pragma may cover variables in the headers alone. In the `.c` files it would also cover static
  variables inside functions, which then aren't defined.
- 12 tables stand inside inline functions of headers. They go into the `.c` file.
- `wf_vi_prefix`, `wf_vi_vex`, `wf_vi_rest` and `cxx_queries` stay in their header as they are: a macro makes the first three with
  its own `static`, and the last one's type has no name.
- `unit.c` uses `sizeof(*eng->init_notes)`, so `WfInitNotes` has to stand in `lower.h`, though no other module names it.
- `BUSTER_HOST_BASELINE` has `no_builtin`, which a declaration may not have.
- `inflate_zlib`, `buster_start_probe` and `buster_start_end` are declared weak, so they stand in front of the pragma.

The scripts are not maintained. The steps that move code will have a tool of their own in `buster14a/buster`.
