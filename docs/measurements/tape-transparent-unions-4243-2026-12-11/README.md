# buster#4243: transparent unions on the tape path (2026-12-11)

GNU's `transparent_union` attribute, on a union whose members aren't all pointers, made the tape path leave for the
full pipeline. That covered the attribute on a union's definition and on a typedef of such a union. The all-pointer
typedef (glibc's `__SOCKADDR_ARG`) was already the path's alias of its first member's type.

The change is [`raw/transparent-unions-7c29e501a.patch`](raw/transparent-unions-7c29e501a.patch). It is
`7c29e501a` on the two #3817 slices ([vector literals](../tape-vector-fills-3817-2026-12-11/),
[shuffles](../tape-shuffles-3817-2026-12-11/)), all three rebased on main `4ec7c5080`. Its rules are clang's,
probed at `-O0` (`raw/probe/`: `probe.c` and clang's assembly of it):

- **The union stays a union**, marked transparent, and is read and written as any union.
- **An argument of the union's type** travels in its first member's convention, whether it goes to a parameter of the
  union or past a prototype's parameters. clang's `useFirstFieldIfTransparentUnion`: a short sign-extended in a
  register, a pointer in one, a record by its own classes, an `__int128` in two registers.
- **An argument of a member's type** initializes the first member that takes it, as clang's assignment checks do. It
  goes into a temporary of the union's and travels as the first member.
- **A parameter** of the union's type is received the same way into the union's slot.
- **`va_arg`** of the union's type fetches its first member's.
- **A return** takes the union's own classes.
- **Compatibility:** GNU's merge makes a parameter of the union compatible with one of a member's type. The path
  applies it where it compares types as C does (`_Generic`, `__builtin_types_compatible_p`, an alias's type).
  Elsewhere the unit leaves: a redeclaration that needs the merge gets a composite type in clang, which the path
  doesn't make, and so does a conversion, comparison or conditional between pointers to such functions.
- **Leaves:** a struct's attribute, the attribute on a union declared without its body, a union aligned past its
  first member, and the attribute said after a function's type took the union. Clang ignores the attribute in some
  cases and says so (`-Wignored-attributes`): a floating or vector first member, members of other sizes, and so on.
  There the unit leaves, and under `-w` the union stays a plain union, as in clang.

## Each side of a call against clang's (`raw/split/`, `scripts/split.sh`)

`callee.c` defines functions of eight transparent unions' parameters: ints, shorts, pointers, small records of ints
and floats, a record of a long and a double, `__int128`, and a 24-byte record. They are taken directly, through
`...` and `va_arg`, and past six register arguments on the stack. `caller.c` calls them with members' values.
`scripts/split.sh COMPILER` compiles each side with clang -O0 and with the compiler's tape path. It links them in all
four pairings with clang's `main.c`, and every pairing must print the same value. With `7c29e501a`'s compiler
(Develop), both sides were the tape path's objects with no leave:

```text
caller=c callee=c: -337623588984575332
caller=b callee=c: -337623588984575332
caller=c callee=b: -337623588984575332
caller=b callee=b: -337623588984575332
```

## The transparent units of `tests/` (`raw/census-main-4ec7c5080.tsv`, `raw/census-7c29e501a.tsv`)

`raw/transparent-units.txt` lists 53 units, taken from a census of every `tests/` unit by the slices' base: those
that compile without an error and whose first leave was for a transparent union. Each was compiled with `-c` and the
gnu17 corpus flags (`--predefines` pinned, `-march=znver5`, the corpus's headers), and its first leave recorded
(`BUSTER_TEST_TAPE_BAILS`):

| First leave | main `4ec7c5080` | head |
| --- | ---: | ---: |
| the attribute on a union's definition | 30 | |
| a typedef'd transparent union with a member that isn't a pointer | 6 | |
| a union aligned past its first member | | 9 |
| a member of a type that has no objects (`_Atomic` members, #4246's) | 3 | 8 |
| the attribute after a function's type took the union | | 7 |
| a parameter of an incomplete record type, or one the path doesn't class | 6 | 6 |
| an expression the path doesn't read | | 4 |
| an attribute the path doesn't know | 3 | 3 |
| a declaration whose type conflicts with an earlier one's (the merge) | | 3 |
| a pointer's conversion between incompatible types (1 from the merge) | 1 | 2 |
| a first member's type the path doesn't pass (`long double`, a vector) | | 2 |
| a constant converted to a member of another class | | 2 |
| others, one each | 4 | 6 |
| **written by the tape path** | **0** | **1** |

The slice moves these units from the attribute's blanket leave to the reasons above. Few were written: the fixtures
were made to probe the attribute's corners. The reasons left say where the next yield is. A union aligned past its
first member needs clang's stack placement of the union itself, and the `_Atomic` members are #4246's.

## G2: sqlite3.c's plain `-c` (9700X)

`scripts/g2.sh` on the 9700X under its lock: `measure-compile --runs 3` medians of user instructions, three orders,
pinned to CPU 2, each compiler a Zen 5 bundle build (`scripts/zen5-build.sh`). sqlite3.c has no transparent union,
and its object is byte-identical in every build below.

The slice's first rebased form, `bcf6fb534`, read **+56,004** over the shuffles `cb5d2d9cd` (`raw/g2-slices.txt`:
main 181,234,200, vector literals 181,234,204, shuffles 181,234,211, `bcf6fb534` 181,290,215). Before the rebase,
`522e9e7e5` had read -12K over its base. The slice's own changes between then and `bcf6fb534` were two fixes, so
these builds attribute the rise:

| Build | What it is | Run | Median | Against the shuffles |
| --- | --- | --- | ---: | ---: |
| `9e0cc965c` | both fixes, before the rebase | `raw/g2-pre.txt` | 181,200,323 | +56,105 over its own base `a68a069fd` |
| `db314d2de` | the parameter loop tests `px != py` first again | `raw/g2-cand.txt` | 181,259,069 | +24,845 |
| `7c29e501a` | the transparent typedef out of `tape_cc_declaration` | `raw/g2-cand2.txt` | 181,233,043 | **-1,202** |

- **The parameter loop** of `tape_cc_types_compatible_as` (about 31K): the first fix computed the merge's test
  before `px != py`, where `522e9e7e5` tested the handles first.
- **The typedef block** in `tape_cc_declaration`, a hot function (about 26K): the `-w` fix hoisted the block's
  `pointers` flag to its start. The block runs only for a transparent typedef. In `7c29e501a` it is
  `tape_cc_transparent_typedef`, `noinline, cold`, and the declaration calls it.

The rebase itself cost nothing: `9e0cc965c`, before it, read the same rise.

## Checks

On `7c29e501a`, Develop build unless named (`raw/local-checks-7c29e501a.txt`):

- test-tape `--cross-check`: 343 programs;
- test-assembly-output: 257 checks, 0 failures;
- CI's five tape rows by the Develop, ASan and MSan builds: all pass, 0 sanitizer reports;
- `check-call-graph`: 0 cycles;
- `tools/ci/selfhost.c`'s qualification in a container: `units=50 smoke=14 probes=5 comparisons=10 executions=10`,
  all 50 units by the tape path.
- **A lane's units** (`tests/tape/lanes/transparent*`, in test-tape's lane test): three units share a header whose
  union is marked, and their objects in one lane are each the unit's alone. In four units that share a header, the
  third marks the union by a typedef after the header, and the fourth's object is its own alone. The fourth is the
  first unit whose replay takes the lane cache's same-snapshot restore, which copies types back only where they are
  noted mutated. A planted fault that drops the mark's note (`tape_cc_note_type_mutated`) survives the three units
  and is caught at the fourth.

On `bcf6fb534` (the code before the G2 fixes), Develop build:

- `test-tape --cross-check` passes. The new driver rows run `tests/tape/selfhost/transparent-unions.c` against clang
  -O0's values at `-march=x86-64-v4` (1 and -7) and v2. The six new refusal rows cover a late attribute, a union
  aligned past its first member, a floating first member, members of other sizes, a union declared without its body,
  and a struct.
- `test-assembly-output`: 257 checks, 0 failures.
- The five rows of `tests/`, c-testsuite and the differential pass.

Before the rebase, three planted faults, at `522e9e7e5`, were caught: the caller's convention (by a leave in a
fixture), the member matcher (by a leave), and the callee's receipt (by a wrong value).
