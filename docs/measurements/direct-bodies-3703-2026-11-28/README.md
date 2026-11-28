# The bodies' independence, before step 5 of the direct path's redesign (buster#3703), 2026-11-28

Step 5 of [the redesign](https://github.com/buster14a/buster/blob/claude/happy-fermat-16yme8/docs/direct-path-redesign.md)
(buster#3702 until it is on `main`) compiles function bodies as tasks on several lanes behind an ordered file scope,
each lane with its own sections, joined by prefix sums. Its page lists among what would refute it "an object that
depends on a name's id, or on which lane compiled a body". This record makes the two checks
[buster#3703](https://github.com/buster14a/buster/issues/3703) asked for before step 5 is built:

1. **Does any object depend on an identifier's id?** No. `c_direct` with its ids handed out in four permuted orders
   gives every one of the corpus's 12,818 compiles the same status, diagnostics, object and path as `main`.
2. **What does a body's compile touch outside itself?** A probe in the generator logs, for each of 68,454 bodies of
   4,688 direct units, its writes that outlive it, its reads of the file scope, and what the file scope changes later
   in what it read. The table below says, for each part of the generator's state, whether a lane owns it, needs a
   version of it, or the join rebases it.

- **buster:** main `96d3052` (with #3701). Both builds are patches here (`patches/`); nothing changes on `main`.
- **Host:** a cloud container (an AVX-512 Xeon), CI's toolchain by `./build.sh --config Release` (clang 23.1.4),
  `BUSTER_DEBUG_INFO=0`. Nothing here is timed: the objects are compared, so no 9700X run was needed.
- **The corpus:** `scripts/run.sh`, the units of buster-performance `direct-tobody-3592-2026-11-28`'s
  `equiv-run-O2.sh`, with this container's paths: buster's `tests/` (and at `-O2`), c-testsuite at AGENTS.md's commit
  (and at `-O2`), Lua 5.4.8 (as is and by its Makefile's flags), musl by `-std=c99` and `gnu99`, `sqlite3.c` and
  `shell.c` in 14 configurations, from the frozen corpus (`tools/ci/fetch-corpus.sh`,
  `preprocessor-391e729af658`). 12,818 compiles; 3,128 of them `main`'s direct path. `scripts/run-nopic.sh` runs
  the same units in their first configuration with `-fno-pic` (6,404 compiles, 1,560 direct), where a choice below
  depends on order.
- `sqlite3.c` alone is the frozen unit with the 9700X job's options; its object is `61550269372a26d9` (2,056,632
  bytes) in every build here, the redesign record's.

## Check 1: an object that depends on an id's value

`patches/ids-permutation.diff` makes `fast_ident_intern` (`c_direct_lex.c`) give the k-th name interned the id
`perm(k)` instead of `k`, by `BUSTER_DIRECT_IDS`:

- `affine:KEY[:FROM]`: `FROM + 1 + (a (k - FROM - 1) + b) mod (49151 - FROM)` for `k > FROM`, `a` and `b` from the key,
  `a` coprime to the modulus. The ids are spread over the whole range and their order is shuffled.
- `reverse:B[:FROM]`: each block of `B` ids reversed.
- The hash table's rebuild (`fast_ident_grow`) walks the permuted ids. With `BUSTER_DIRECT_IDS_LOG` the compile prints
  its first ids: `affine:1` gives `41263 42362 43461 ...` on `sqlite3.c`, `reverse:64` gives `64 63 62 ...`.

**What the code requires of an id:** that it is not 0, unique, and below 49,152 (`BUSTER_FIDENT_MAX_IDS`): the names'
entries, the generator's `sym_cur`, `tag_cur` and `member_stamp` (sized `env_cap`, the table's capacity), the two
macro bit sets (769 words) and the spelling cache's 16-bit id. **Nothing requires the 158 seeded keywords and
builtins to have the first ids, or ids in a block:** three of the four runs permute them with the rest; the fourth
(`affine:3:260`) keeps the first 260 ids as `main` hands them out and permutes the rest. The builtins' names that
`fast_cc_init_state` interns get whatever id comes next on `main` already.

| run | compiles | the same status, diagnostics' hash, object's hash and path as `main` |
| --- | ---: | ---: |
| `affine:1` | 12,818 | 12,818 |
| `affine:2` | 12,818 | 12,818 |
| `reverse:64` | 12,818 | 12,818 |
| `affine:3:260` | 12,818 | 12,818 |

`results/equiv-main.tsv.zst` is `main`'s table (`equiv-main-nopic.tsv.zst` its `-fno-pic` pass's); the four runs'
tables have its SHA-256, the decompressed file's (`results/equiv-sha256.txt`; `equiv-summaries.txt` has each run's
counts by path).

**Verdict: no leak.** The places where an id's value is used other than as an index, and why none reaches an object:

- `fast_ident_grow` reinserts the names in id order: the slots' places change, no answer does.
- The `-Wunsequenced` log's bloom bit (`BUSTER_FSEQ_BIT(identity)`, `c_direct_cc.c`) hashes the name's id. A false hit
  only sends the expression to the exact check (`fast_cc_sequenced`), whose answer compares ids for equality.
- The member hash (`fast_member_hash_put`) keys on the record's index and the member's id. Its probes compare whole
  keys; if its 4,096 slots ever fill, the entries kept are the first inserted, whatever their hashes.

**For the design:** the redesign makes a new name's id its slot's place. A table of 2 MB with two slots a line has
65,536 places: past 49,152, and past the spelling cache's 16-bit id. The id-indexed tables would need the slot count
as their size, and a lane's scope (below) shouldn't be a copy of them.

## Check 2: what a body's compile touches outside itself

`patches/probe.diff` adds `c_direct_probe.c` (included by `c_direct_types.c`) and hooks. With
`BUSTER_DIRECT_PROBE_LOG=DIR`, a compile writes `DIR/PID.log`; unset, nothing changes. The probe:

- **wraps each body's compile:** in place (`fast_cc_compile_func` from the file scope), checked where defined
  (`fast_cc_check_body`, an inline body, whose object writes are then undone) and deferred (compiled at the unit's
  end because something referenced it);
- **snapshots the generator's state at a body's start and compares it at its end**, after a check's restore: the
  file-scope symbols and types field by field, the type, member, parameter and member-hash tables, `sym_cur`,
  `tag_cur` and `member_stamp`, the names table, the preprocessor's pools, the counters and caches, the ready bits,
  and the object (each section's bytes before the body, its relocations, its symbols, its unwind records, its
  alignments), so that a write anywhere in the generator is seen without a hook at each write;
- **hooks the reads:** all 39 name lookups (`sym_cur[...]`) and 6 tag lookups (`tag_cur[...]`) outside the binds
  themselves, the member lookup, and `x86_lea_sym`'s choice between the GOT and a PC-relative address; and the
  section allocations (`fast_obj_alloc_section`, and the array of unknown size that `fast_cc_init_static` grows in
  place);
- **compares the file scope between two bodies** and logs every change to an entry an earlier body read;
- **keeps each checked inline body's code** (bytes and relocations, by function) and compares the deferred compile
  at the unit's end with it.

The probe's compiler gives every compile of both corpora the same table as `main`'s (`results/equiv-sha256.txt`).
`scripts/probe_sum.c` sums the logs of the units that compiled on the direct path.

| | units | bodies in place | checked | deferred | their tokens |
| --- | ---: | ---: | ---: | ---: | ---: |
| `sqlite3.c` | 1 | 2,667 | 7 | 1 | 525,539 + 616 + 413 |
| the corpus and its `-fno-pic` pass | 4,688 | 39,527 | 27,371 | 1,556 | 7,466,532 + 1,566,487 + 79,381 |

(`results/probe-sqlite.txt`, `probe-corpus.txt`, `probe-nopic.txt`, `probe-all.txt`; `probe-sqlite3.log.zst` is
`sqlite3.c`'s log, a line a body; `probe-later-changes.tsv.zst` every later change below, by unit.)

### The reads

| | `sqlite3.c` | all |
| --- | ---: | ---: |
| name lookups in bodies in place | 163,907 | 2,148,795 |
| ... that found a file-scope symbol | 56,759 | 752,163 |
| ... distinct symbols, summed over the bodies | 14,047 | 187,745 |
| ... that found nothing (a builtin's name, a known-zero index) | 700 | 10,689 |
| tag lookups that found a file-scope type (distinct, summed) | 122 | 2,652 |
| member lookups in a file-scope record | 32,832 | 398,405 |
| **file-scope entries bound after the body's definition began, read by it** | **0** | **0 of 68,454 bodies** |

No body, in place, checked or deferred, read a symbol or a tag declared after its definition began. A deferred body
compiled at the unit's end sees the whole file scope, and **all 1,556 deferred bodies made the same bytes and
relocations as their check where they were defined** (`C ... same`): on the corpus, the version a body would have
by its place gives today's code.

### The file scope after a body

Every change the file scope made, after a body, to a symbol or a type that body read:

| change | after a body read it | `sqlite3.c` | what it needs |
| --- | ---: | ---: | --- |
| a function's type replaced by its definition's (the symbol's type word) | 5,835 | 500 | nothing for the code: all 5,835 are the same signature by the generator's own test (`fast_cc_types_identical`); a version, or no write, so that no lane reads the word as it changes |
| a record completed in place (complete, size, alignment, members, its ABI classes) | 98 | 7 (`Pager`, `Wal`, `Btree`, `sqlite3_backup`, `VdbeSorter`, `VtabCtx`, `WhereInfo`) | a version: the completed record a new entry, as the design says |
| a tentative definition given its initializer later | 11 | 1 (`sqlite3_temp_directory`) | the version's "defined" (below) |
| a tentative definition placed in `.bss` at the unit's end | 444 | 6 | the same |
| a function defined at the unit's end (a deferred body) after a body referenced it | 93 | 0 | the join |
| a prototype for an old-style declaration, another signature, nonnull parameters merged into a type | 0 | 0 | |

Code reads a later change in one place: **`x86_lea_sym`** (`c_direct_x86.c`) takes the GOT for a global of default
visibility whose object symbol has no section yet, and `lea [rip + sym]` once it has one. With PIC (every
configuration of the corpus but `-fno-pic`) a global takes the GOT whatever its state; without it the choice follows
whether the symbol was defined before the body in the object:

| without PIC | choices | in bodies |
| --- | ---: | ---: |
| PC-relative: defined before the body | 197 | |
| GOT: a tentative definition (placed in `.bss` at the unit's end) | 349 | |
| GOT: a function or object defined later in the unit | 12 | |
| GOT: never defined in the unit (no order changes it) | 148 | |
| all (`sqlite3.c -fno-pic`: 24 in 18 bodies, 19 PC-relative, 5 GOT for objects defined later) | 706 | 171 |

So 558 of them depend on what was defined before the body. Today that is the object's state, which other bodies write
(a function's symbol gets its section at its body's end). With lanes it must be the file scope's version: "defined
before this body, by a definition, not a tentative one", or `-fno-pic` objects change.

### The writes that outlive a body

By kind of body, summed (`sqlite3.c` in parentheses where it has any):

| state | in place | checked (after the restore) | deferred |
| --- | ---: | ---: | ---: |
| file-scope symbols changed | 83,158 (5,191) | 34,771 | 1,769 |
| ... their own function's `defined` (a check's is 2) | 39,527 (2,667) | 27,371 | 1,556 |
| ... `referenced` (a check's is 2) | 43,916 (2,570) | 7,400 | 213 |
| ... `push_marks`, the library-purity answer kept at a function's first use | 39,691 (2,322) | 7,230 | |
| ... `obj_sym`, the object symbol made at the first reference or at the body's end | 50,073 (2,676) | | 192 |
| file-scope types changed | 0 | 0 | 0 |
| types made (pointers, arrays, functions, records of a body's own) | 29,090 in 7,633 bodies (1,576) | 792 | 48 |
| members made; member stamps; parameter types made | 724; 586; 1,764 (27; 27; 146) | 636; 636; 0 | 96; 96; 0 |
| member-hash slots written | 0 | 0 | 0 |
| `sym_cur`/`tag_cur` binds, all undone by the body's end | 214,248 (15,684) | 100,671 | 6,139 |
| names interned; the preprocessor's tokens and pools | 0; 0 | 0; 0 | 0; 0 |
| inline bodies made ready (`fast_cc_reference`) | 1,415 by 1,112 bodies (1) | | 141 by 138 |
| static locals (`static_local_seq`) | 1,609 in 1,129 bodies (112) | | |
| cached `.rodata` constants first made (`ro_sign_f32_off` and its six kin) | 58 by 55 bodies (3) | | |
| labels and fixups left at a body's start or end | 0 | 0 | 0 |
| bytes before the body's start changed (sections, relocations, symbols) | 0 | 0 | 0 |

And the object, from bodies in place (the deferred bodies add 153,060 bytes of code, 406 relocations to symbols and
192 object symbols):

| | `sqlite3.c` | all |
| --- | ---: | ---: |
| `.text` | 1,252,441 bytes, 2,667 bodies | 16,666,406 bytes, 39,527 bodies |
| `.rodata` allocations | 212 in 111 bodies | 3,264 in 1,692 bodies |
| `.data`, `.data.rel.ro`, `.bss` allocations | 24, 18, 1 | 268, 238, 164 |
| `.rodata.str1.1` | 29,833 bytes, 395 bodies | 383,101 bytes, 5,916 bodies |
| bodies whose allocations a rebase by the section's length at their start would move (the length isn't a multiple of their largest alignment) | 28 | 335 |
| `.rela.text` | 16,006 | 222,814 |
| ... to a file-scope symbol's object symbol | 14,499 | 199,570 |
| ... to a static local the body made | 141 | 2,246 |
| ... to the body's own `.rodata`, `.rodata.str1.1` | 149, 1,217 | 2,418, 18,580 |
| ... into an earlier body's `.rodata` (a cached constant) | 6 | 66 |
| `.rela.rodata`: jump tables, to `.text` with the body's own offsets as addends | 1,479 | 20,684 |
| `.rela.data` and `.rela.data.rel.ro` (static locals' initializers) | 770: 439 to `.rodata.str1.1`, 331 to symbols | 8,844: 4,912 and 3,929, 3 to static locals |
| object symbols made | 2,788: 536 first references, 2,140 own, 112 static locals | 51,682: 17,381, 32,692, 1,609 |
| earlier object symbols the body defined (referenced before their body) | 527 | 6,835 |
| `.strtab` | 52,058 bytes | 797,188 bytes |
| unwind records | 2,667 | 39,527 |

**The deferred bodies' order.** Today the unit's end compiles the ready inline bodies by a cursor over their indices,
wrapping, so that one a deferred body readies can come before one readied earlier. The probe logs the ready set when
the unit's end starts and what each deferred body readies; `probe_sum` replays the cursor from them (it gives the
order compiled in every unit) and compares rounds: all ready bodies in index order, then all they readied, and so
on. **In all 992 units with a deferred body, rounds give today's order**; 105 of them have a deferred body that
readies another, and none needs more than three rounds. Rounds and the cursor differ where a body readies one whose
index falls between two of its own round's; none does here, but the join should replay the cursor, which needs only
each body's readied set.

## The generator's shared state, for lanes

**Read-only for a body:** the token stream and the preprocessor's pools (no body changed them); the names table (no
body interned a name: two paths can, a builtin's library name, `c_direct_cc.c:6647`, and `fast_cc_raw_name`, and the
versioned table takes them); the deferred and alias tables; and the file-scope symbols and types but for the marks
below.

| state | today | in a body | for lanes |
| --- | --- | --- | --- |
| file-scope symbols' declarations (type, storage, attributes, `defined`, `is_tentative`) | shared table, mutated by the file scope | read (752,163 lookups) | **a version**: 5,835 type words and 548 definitions (455 of them objects' places) change after a body read them |
| file-scope types | shared table, completed in place | read | **a version**: 98 records completed after a body read them; the completion a new entry |
| `x86_lea_sym`'s "defined yet" without PIC | the object symbol's section | read: 558 choices that order decides | **a version**: defined before the body, not tentatively |
| a symbol's `referenced` | file-scope symbol, set at first reference | set (43,916 + 7,400 by checks + 213) | **the join**: the union; it readies the deferred bodies (unit-end `-Wundefined-internal` reads it too) |
| the ready bits | shared bit set | set (1,415 + 141) | **the join**: each body's readied set; the cursor replayed for the order |
| a function's library purity (`push_marks`, `pad_sym[0]`) | memo at the first use, from the driver's callback | written (39,691 + 7,230) | **a lane's own** memo, or answered once at the declaration (the callback must then be safe to call from a lane) |
| a symbol's `obj_sym` and the object's symbols | made at the first reference, in compile order | 17,381 first references, 32,692 own, 1,609 static locals | **the join**: each body's symbols in first-mention order; the final index the first mention in body order (the writer's `final_idx` remap already rewrites every relocation) |
| an earlier object symbol's definition | written by its body | 6,835 + 1,556 deferred | **the join** |
| `.strtab` | appended at each object symbol | 797,188 bytes | **the join**: names written in the final order |
| `static_local_seq` | unit-wide counter in static locals' names (`name.N`) | 1,609 | **the join**: `N` a prefix sum; the name written then |
| `.text` and the unwind records | appended, each body at a 16-byte boundary | every body | **the join**: prefix sums of the bodies' sizes rounded to 16; an unwind record's start rebased |
| `.rodata`, `.data`, `.data.rel.ro`, `.bss` allocations | appended with each allocation's alignment | 3,934 | **the join**: each body's allocations replayed in order (a rebase by the body would move them in 335 bodies) |
| `.rodata.str1.1` | appended, byte-aligned | 383,101 bytes | **the join**: a prefix sum |
| relocations | appended | 252,342 | **the join**: places rebased by their section's base; addends into the body's own allocations and text (jump tables) rebased; symbols by the final index |
| the seven cached `.rodata` constants | made by the first body that needs one | 58 made, 66 references from later bodies | **the join**: the first body in order makes each; the others' references point there |
| types, members, parameter types, member stamps and serial, the member hash | shared tables, appended | 29,090 types, 724 members, 1,764 parameter types | **a lane's own** (no file-scope entry points at them: no body changed a file-scope type or symbol type) |
| `sym_cur`, `tag_cur` | shared arrays by id, written and undone | 214,248 binds | **a lane's own** scope over the file scope's version |
| the symbol stack past the file scope, labels, fixups, the scratch arena, the function's state (`cur_*`, `dead`, `live`) | reset by each body | | **a lane's own** |
| a check's leftovers (types 792, members 636, its marks) | stay after the restore | | the check's lane; harmless appends today |

## What the join's inputs have to be

From each body, in the order of the bodies:

1. **Its code**, its size, and its unwind record's length.
2. **Its allocations in order** (`.rodata`, `.data`, `.data.rel.ro`, `.bss`: section, size, alignment) and its
   `.rodata.str1.1` bytes. Replayed in order they give today's places; a rebase by the body alone moves them in 335
   of 39,527 bodies.
3. **Its relocations, each with what its target is:** a file-scope symbol (by the symbol, not an object index:
   199,570 from code, 3,929 from data), a symbol the body made (2,249), a place in its own allocations (2,418 `.rodata`,
   23,492 `.rodata.str1.1`), a place in its own code (20,684, the jump tables), or a cached constant (66).
4. **The symbols it mentions, in first-mention order**, and the definitions it gives (its function; its static locals,
   1,609, numbered at the join).
5. **Its referenced set** (or the deferred bodies it readies): the union is what the unit's end compiles, in the
   cursor's order replayed from those sets. Rounds of tasks gave that order in every unit here, with at most three.
6. **Its first uses of the seven cached constants.**

The second round needs no second front: a deferred body's code was the same compiled where it was defined as at the
unit's end in all 1,556 cases, so its check's code could be kept and emitted when the join finds it reachable
(1,556 compiles, 79,381 tokens, fewer).

## Running it again

- Check 1: apply `patches/ids-permutation.diff` to buster `96d3052`, `./build.sh --config Release`, copy
  `build/compiler`; then `BUSTER_DIRECT_IDS=affine:1 scripts/run.sh COMPILER OUT.tsv` (and `affine:2`, `reverse:64`,
  `affine:3:260`), and `scripts/run.sh MAIN-COMPILER MAIN.tsv`; compare the tables.
- Check 2: apply `patches/probe.diff` the same way; `BUSTER_DIRECT_PROBE_LOG=DIR scripts/run.sh COMPILER OUT.tsv` and
  `scripts/run-nopic.sh`; `clang -O2 -o probe_sum scripts/probe_sum.c && ./probe_sum DIR/*.log`.
- `run.sh` and `run-nopic.sh` take the inputs' places from `B`, `C`, `L` and `T` (the buster checkout, the frozen
  corpus, Lua's `src`, c-testsuite's `single-exec`); `one.sh` is the tobody record's, with `KEEP=DIR` to keep the
  objects.
