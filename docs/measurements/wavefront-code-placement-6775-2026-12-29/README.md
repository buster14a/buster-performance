# Which functions move when cold text grows?

Offline ELF experiment for [buster #6775](https://github.com/buster14a/buster/issues/6775).
The driver is from `c9bc9002d44b010be71917b8c7b3b02bc70ceee6`.
The proposed link and the test are in `fdadc03e58ca4ee9c384386b6e86b673434b18f2`.
There are no new timings here.
See the [review follow-up](review/README.md) for the updated base and two-copy debug controls.

## Why these controls

At `d7d6075c3`, adding an uncalled cold function of
[4,080 bytes](../wavefront-constants-c2-c3-2026-12-28/placement-of-c3/control-4080.txt)
cost Lua 0.40% on average and 0.78% at the slowest placement on the 9700X.
[4,160 bytes](../wavefront-constants-c2-c3-2026-12-28/placement-of-c3/control-4160.txt)
cost 0.39% and 0.62%. These are controls from #6672. They explain a possible source
of variation. They give no credit against that PR's 1.48% regression or any future result.

## Experiment

Compile the unity object once per pad and reuse it across four links. In separate
trials extend the actual input section with zero bytes using `llvm-objcopy`, read it
back and compare it with the requested contents, then relink. No function is called.
This isolates text length from changes to inlining, code generation, metadata and data.
Match all 186 ordinary, 213 warm and 15 hot function symbols in the object to their
full virtual addresses in the two binaries. A page-sized move counts.

| Input grown | Bytes | Functions moved at p0 with the default link | At each of the other seven pads | At all eight pads with the proposed link |
| --- | ---: | --- | --- | --- |
| `.text.unlikely.` | 4080 | 414 | 414 | 0 |
| `.text.unlikely.` | 4160 | 414 | 414 | 0 |
| `.text.wf_cold_tail` | 4160 | 213 warm, 15 hot | 213 warm | 0 |
| `.text.wf_cold` | 4160 | 15 hot | 0 | 0 |
| `.text.wf_cold_end` | 4160 | 0 | 0 | 0 |

At positive pads the module assembly in `engine.h` already puts the hot sections ahead
of the engine's named cold sections. The default script still collects Clang's
`.text.unlikely.*` ahead of both. Checking p0 alone misses this distinction.

## Choosing the order

All three alternatives keep those 414 addresses fixed in the 40 cold trials per order.
All four links give each of the seven sweep symbols eight page offsets and at least four
cache-line offsets. The last two columns below count hot functions that moved in separate
4,160-byte controls at p0.

| Link | Order | GNU size text at p0 | Grow ordinary text | Grow warm front end |
| --- | --- | ---: | ---: | ---: |
| base | default | 2463307 | 15 | 15 |
| tail | move known cold sections to the end | 2463661 | 15 | 15 |
| warm | ordinary and warm, then hot, then the rest | 2463987 | 15 | 15 |
| head | hot, then ordinary and warm on a fresh page, then the rest | 2462890 | 0 | 0 |

Use **head**. It keeps hot code independent of both ordinary and warm growth and
doesn't require a list of cold section names. Input order preserves the back-end head
and walk. A new page after the hot group lets the ordinary sweep pad move ordinary and
warm functions by the requested offset within the page, independently of the size of
the preceding hot pads. Archive members stay with the default linker script.

Growing ordinary text still moves all 213 warm functions. Cold callees, branch
displacements and data can still move or change, and source changes can affect code
generation. The link changes the baseline placement. It needs the complete 9700X
comparison against main, with the same 1% limit on the slowest placement of any corpus.

## Reproduce

From the buster checkout at the proposed revision with its pinned tools on PATH,
run `bash /path/to/this/record/reproduce.sh /path/to/empty/output`. The script leaves
its temporary build directory for inspection. This run used Clang 23.1.4, the
`znver5` host flags, GNU ld 2.44 and Debian glibc 2.41. Static library versions can
affect the addresses and hashes.

* `movement.tsv` has the counts from all 160 cold trials. `other-growth.tsv` has
  the four extra p0 controls for each order including diagnostics and exception code.
* `addresses.tsv` lists the seven tracked functions plus the entry and back-end
  head. `placements.txt` is the output of `wf_bench --check-placements --line-places 4`.
* `links.sha256` and `size.tsv` cover the 32 unmodified links. GNU `size`'s text
  count includes read-only data and excludes gaps between sections.
* `tail.ld` and `warm.ld` are the alternatives. The proposed script is
  `src/buster/app/cc.ld` in buster.
