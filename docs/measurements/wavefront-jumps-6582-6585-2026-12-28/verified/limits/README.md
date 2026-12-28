# Stack limits and longer jump chains

Cloud and minipc independently produced the same [stack results](limits.tsv)
and [new work counts](counts.tsv). The tested revisions are
`100934651f685136b7fdc3593431f3b2d56f5768` and
`2702e2b9a6bc69fe68cee5521e3070c0fcb6c6a0`.
These are generated-program and source-work checks, separate from
the [9700X measurements](../../sweep/).

## Stack use in the program from #6585

The 128-array case uses 65,536 extra semicolons and one unused label.
The same input without the label is the negative control. For each
table row the smaller limit is eight KiB times the number of arrays.
The bigger limit is twice that. The frame sizes below are the
hexadecimal immediates in f's first sub from rsp.

| Arrays | Driver | Parent frame | PR frame | Parent copies | PR copies | Smaller limit |
| ---: | --- | ---: | ---: | ---: | ---: | ---: |
| 128 | cc | 0x101008 | 0x80828 | 128 | 0 | 1 MiB |
| 128 | opt | 0x100068 | 0x80058 | 128 | 0 | 1 MiB |
| 1,024 | cc | 0x808008 | 0x404008 | 1,024 | 0 | 8 MiB |
| 1,024 | opt | 0x800068 | 0x400058 | 1,024 | 0 | 8 MiB |

All four sizes (128, 256, 512 and 1,024) gave the same result for both drivers.

* The unmodified parent with the label (`main`) took SIGSEGV at
  the smaller limit and returned zero with more stack.
* The unmodified parent without the label (`nolabel`), the parent
  with [only the shortcut removed](../../controls/) (`main-oracle`)
  and the reviewed change (`dups`) all returned zero at both limits.
* The PR and full-scan control gave identical object bytes. The
  optimizing driver retains 16 bytes of extra frame space for the
  labeled variant compared with removing the label.

The smaller limit at 1,024 arrays is the default soft limit of both
shells. Each trial set the limit explicitly before exec. The failure
at the smaller limit belongs to the compiled parent program. It is
evidence of the stack cost of temporary arrays. With enough stack
every tested build returned the expected answer.

## Work as the input grows

The first three rows in each family come from
[the original comparison](../precise-run.tsv). Additional rows are
in counts.tsv. For the six new inputs and driver combinations,
both the production PR and its counting build gave the same object
as the unmodified parent. Each of the six executables returned zero.
Counts in a row have different units, so they should not be added
or converted into a timing.

### Exits to one target with one VLA

| Exits | Origin windows, either driver | Candidates | cc grammar tokens | cc cleanup steps | opt lexical tokens | opt steps |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 1,024 | 145 | 1,024 | 9,237 | 1,024 | 9,236 | 2,052 |
| 2,048 | 289 | 2,048 | 18,453 | 2,048 | 18,452 | 4,100 |
| 4,096 | 577 | 4,096 | 36,885 | 4,096 | 36,884 | 8,196 |
| 8,192 | 1,153 | 8,192 | 73,749 | 8,192 | 73,748 | 16,388 |
| 16,384 | 2,305 | 16,384 | 147,477 | 16,384 | 147,476 | 32,772 |

The ordinary reader looks up one label and makes one cleanup
comparison per exit. Over a 16-fold increase in exits, the grammar
count grew by a factor of 15.97 and cleanup steps by 16. The opt
reader handles this case with the lexical check, with no grammar
tokens. For comparison, the [parent](../../parent.tsv) used
9,463,828 then 37,802,004 then 151,101,460 label steps in cc at
the first three sizes, plus the separate brace-depth walks.

### Initializers followed by forward jumps

| Initializers | Earlier labels | Windows | Candidates | Row lookups | List queries | Copy decisions |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 256 | 64 | 80 | 256 | 577 | 256 | 0 |
| 512 | 128 | 159 | 512 | 1,153 | 512 | 0 |
| 1,024 | 256 | 317 | 1,024 | 2,305 | 1,024 | 0 |
| 2,044 | 511 | 631 | 2,044 | 4,600 | 2,044 | 0 |

Both readers have these counts. The last row uses all 512 names that
cc allows, including the target. For every row, each initializer
makes a constant-time crossing test. The reader need not inspect the
initializer for an alias once it knows there is no crossing.

### Scope queries with a proper subrange

The [range inputs](../precise-extended.tsv) require both boundaries
of the label interval. The step count includes index work. Dividing
by N log2(N) gives a check against the [work bound](../final/).

| N | cc steps | cc steps / (N log2 N) | opt steps | opt steps / (N log2 N) |
| ---: | ---: | ---: | ---: | ---: |
| 64 | 1,639 | 4.27 | 1,581 | 4.12 |
| 128 | 3,811 | 4.25 | 3,562 | 3.98 |
| 256 | 8,671 | 4.23 | 7,911 | 3.86 |
| 512 | 19,419 | 4.21 | 17,380 | 3.77 |

## Reproduce

Compile [shape.c](../../shape.c) and limit.c with a C17 compiler.
Use the builds in [the final record](../final/) and the trace build
from [the counter instructions](../../indexed/). Use the same
driver flags throughout, -std=c17 -c plus --wf-opt -O2 for opt.
Compile each file in its own process. Link with gcc. For a stack
trial the limit argument is in KiB. The following commands use the ordinary driver.

```sh
cc -std=c17 -O2 ../../shape.c -o shape
cc -std=c17 -O2 limit.c -o limit
./shape long 128 > long.c
./shape long 128 65536 control > no-label.c
"$CC_BIN" -std=c17 -c long.c -o long.o
gcc long.o -o long
./limit 1024 ./long
./limit 2048 ./long
objdump -dr long.o
./shape exit 16384 > exit.c
./shape forward 2044 > forward.c
```

Count rep movsb in ordinary objects and memcpy relocations in
optimized objects. For the large exit and forward shapes compare
objects with cmp and read the eight counters on stderr from the
instrumented PR driver. The limits apply to generated executables
only. Compilation always runs with the host's normal stack.
