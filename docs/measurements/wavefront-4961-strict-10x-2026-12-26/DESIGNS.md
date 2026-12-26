# Competing machines and their failure modes

[Limits](LIMITS.md) starts with the measured cost of one thread. [Results](RESULTS.md) compares complete commands. This note explains how each experiment could change those costs. The short names identify executables, diffs and table rows. Each alternative starts at [the common source revision](AUDIT.md), with explicit combinations only where marked. A design may replace one interface, one whole machine, or several interfaces at once. They are **bounded implementations**, using the general C path whenever the experiment cannot establish its preconditions. Every transition into and out of the alternative is inside the timer. The [checks](CORRECTNESS.md) include failures found while establishing those boundaries.

**Handoff status.** The following pages cover alternatives at different stages. A price is a model. A build or a fixture pass alone says nothing about throughput. Use [the ranking](RESULTS.md) to identify the six complete paired comparisons and the partial Region comparison. Files marked planned need [new measurements](unrun/index.tsv). In the initial coverage table the uncollected direct-feed columns are placeholders. Ignore those zeroes.

## How to read the prices

* Measured elapsed ratios, faults, RSS and estimates in **cycles per entered byte, lex position and pp position** for all candidates are in [paired.tsv](tables/paired.tsv). When several projects share one command, compilation work and startup stay together. The absolute cycle estimates multiply the reference uninstrumented PMU median by the time ratio on matched placements. [deltas.tsv](tables/deltas.tsv) has actual counter medians, ratios and differences from the separate mechanism tests. Both the ratio and the underlying measurements matter.
* To estimate a replacement before looking at times, assign it a deliberately broad set of stages. For each stage total D in a C-cycle command, charge the replacement qD. For N bytes or tokens use `(C − D + qD) / N`. A realistic q must pay for setup, all successful and unsuccessful probes, slow cases and representation conversion. Setting q = ½ is a sensitivity test. Setting q = 0 bounds the benefit of local work removal with **all other costs fixed**. Neither is an assertion that the replacement can be free. [Full prices](tables/domains.tsv) and [totals](tables/domain_totals.tsv) include the weaker and stronger scenarios. A second test prices the *current* ops and wrong turns of those domains against the 10× budget, in [the stage analysis](LIMITS.md).
* Lookup keys, live tables and touched-page counts below specify what must fit. [recount.tsv](tables/recount.tsv) measures actual operand movement, branches, instruction bytes executed and 50%, 90% and 99% dynamic instruction-start line counts at pad zero. Multiply `lines90` by 64 to obtain bytes. The share of instructions starting in the 512 most frequently used lines measures concentration at 32 KiB. It does not simulate an L1I. [pages.tsv](tables/pages.tsv) gives the initial memory experiments' residency and fault observations. Small-unit startup includes the varying cost of touching private data and newly mapped executable pages.
* The response to difficult inputs matters more than a speed for a successful subroutine. [coverage.tsv](tables/coverage.tsv) gives both project and TU size band totals. The planned reach files below would report **unused** units in which a mechanism has no effect, and any remaining guard or startup cost still counts. Summing rows for both projects and size bands would count the same work twice.

## From bytes to named tokens

### Direct events from the source (`feed`)

[Code](lab/feed.h) · [integration](patches/feed.diff) · Price `feed`, lex and name stages

A streaming reader classifies 64 source bytes and converts surviving event bits directly into final token kind and payload. The spelling is live at that point. Short and medium names go straight to exact lookup, and small integer literals are resolved at once. There is no vector of provisional offsets to revisit, no per-name index list and no second pass to intern those events. Blocks with no possible macro can reach the lowerer as they stand. Blocks with macros still run expansion. Full lexical analysis handles conditional directives, ambiguous spellings, comments with splices, literals and translation-phase hazards. Pending expansions, replay and other resumable states stay in the regular reader.

This exchanges bandwidth for a chain from the next bit to its length, its hash, its set probe and the next output, with branches for class, miss, boundary and exceptional spelling. Only constant-sized local state is needed, plus the same dictionaries and output tile. A run ends within 2,048 positions. The ordinary reader gets at most 128 positions on a normal refusal before another chance to stream. Long runs amortize the call and tag checks. Tiny macro-heavy files can pay for many transfers. Matching the original cuts was **not** assumed. It exposed a real old-style declarator bug [#6486](https://github.com/buster14a/buster/issues/6486). The locally tested workaround is narrow. An independent scanner would also need to track future preprocessing and location changes. The counters distinguish `F_events`, `F_direct` and the regular lexer's remaining output.

### Masks as queues (`rank`)

[Code](lab/ranks.h) · [integration](patches/rank.diff) · Price `rank`, name stage

Keep the byte scanner. Consume each slice of 64 positions horizontally with the masks themselves as the queues. Drain classes directly, including numbers, long identifiers and repairs. This eliminates several per-name writes and later rereads, separate prefetch and length queues, and use of the tile as queue scratch. The spelling tables, exact collision resolution, dynamic line tracking and macro tagging remain. The extra working state is the live masks, temporary vectors and a bounded miss context. There is no translation-unit-sized allocation or initialization.

The cost is now controlled by a bit scan, one or more dependent key loads and a set probe, repeated for each set bit. Heterogeneous classes lose the memory-level parallelism of the longer original queues. Empty and rare classes are branches. Test on both the many short lists in musl and the very long runs in the RAD sources. Every repaired numeric and punctuation boundary must agree with the old scanner. This change replaces scheduling, without imposing a new public token representation.

### A short identifier as a six-bit string (`quotient`)

[Code](lab/quotient.h) · [integration](patches/quotient.diff) · planned `spelling.tsv` · Price `quotient`, name stage

There are 63 characters in the ordinary ASCII identifier alphabet. Assign them digits 1 through 63 with zero as a terminator. Up to eight characters need 48 bits. Multiplying by an odd number modulo 2⁴⁸ is a permutation. Ten high bits address one of 1,024 entries. The other 38 bits prove identity. The same 64-bit entry holds an 18-bit ID and an 8-bit token kind. Code zero is empty. A collision replaces an entry and **cannot** turn another spelling into a hit. Unusual characters, an unsupported ID or a location-sensitive result use normal lookup. All entries die at the end of one interval with immutable directive state. This is a working dictionary for the current text.

Eight lookups share gathers of positions, lengths and spellings, byte table permutations, two multiply-adds, a bit rearrangement, an integer multiply, one more gather and a masked scatter. Unresolved lanes are compressed and settled together in source order. Keywords and macro tags need separate kind writes. The last incomplete group goes directly to ordinary lookup. The critical question is how often a **whole** group avoids an escape and how many small intervals must each initialize 8,192 B. That initialization consumes a sixth of L1D capacity for an active interval, in addition to the authoritative tables. There is no fill until the first eight names. On a barrage of deliberate collisions all eight can miss and the extra work is pure loss. [Checked mode](tests/spell.tsv) re-resolves all predicted answers. Lifetime, dynamic line expansion, source offset range and growth of the ID space must remain explicit if this ever becomes a primary representation.

## Preprocessing as transactions

### Boolean clauses and bounded conditional intervals (`guard`)

[Code](lab/predicates.h) · [integration](patches/guard.diff) · Price `guard`, lex and expansion

Instead of interpreting one token at a time and separately finding the logical line, prove a closed grammar for up to eight optionally negated `defined(name)` atoms joined by `&&` and `||`. Validate the entire line before doing lookups. Evaluate only the dependencies needed by C short-circuit semantics. A false result can authorize one verified non-nested interval of at most four 64-byte chunks up to a literal `#endif`. Other directives, escapes, quotes, comments, trigraph or digraph hazards, nesting, `#elif`, `#else` and malformed syntax return to normal handling. The price includes those refusals. No header identity or macro spelling is assumed.

A clause takes six bytes including padding, 48 B for the eight. Each spelling still depends on the preceding endpoint. Set membership and version tracking are real costs. An inactive interval has a mask branch per block plus tests of the directive starts. Short, similarly shaped conditions can win in independent headers. A large heterogeneous file can gain little and still pay for the additional test and code. Audit valid and invalid short circuits as well as counter and location macros on each change. The two reach denominators in the coverage table are all tested conditionals and false fast conditionals respectively.

### Commit adjacent identifiers and macros together (`ledger`)

[Code](lab/ledger.h) · [integration](patches/ledger.diff) · planned `rate.tsv` · Price `ledger`, lex and expansion

The existing front end already parses a streak of up to eight definitions into 160 B of columns. Instead of making eight independent calls to publish a name and a definition, prove the largest safe prefix with two consecutive ordinal ranges. Reserve places for exact spellings in source order. Resolve duplicates, pre-existing names, lazy built-ins, full sets, capacity, large keys and complicated definitions at the boundary. Publish offsets, lengths, links, tags, generation effects and membership together with vector stores and bit ranges. Normal preprocessing observes all definitions in source order. The small extra vectors and local hash values replace no permanent dictionary.

A pair of names can contend for the same set. Reserving an entry while scanning is essential. The first refusal limits throughput, however many following rows look easy. Both bit ranges may straddle a 64-ID boundary. Hashing, keyword tests, general parsing, full-width definitions, rescanning and Bloom updates remain. Initialization is per streak. Tiny runs have poor amortization. Large headers with many new constants are promising. Exact undo and persistence machinery make this a particularly high-maintenance change on native lists, which are kept on their established paths where necessary.

### Materialize replacement descriptions on observation (`defer`, `ordinal`)

[Code](lab/deferred.h) · [individual](patches/deferred.diff) · [joint](patches/ordinal.diff) · planned `bill.tsv` · Prices `defer` and `ordinal`, lex and expansion

A macro has a compact expansion entry, another indexed by its identifier, a dependency word, and a 48 B general record. Some never need that last form. A nonzero dependency word with a zero low byte cannot encode a valid nonempty list or the all-ones sentinel. Use a reserved bit pattern to hold a tag and 21-bit length. Put the original payload in the high word of the per-macro entry. Integer, empty and lazy definitions can now publish their real IDs, versions, membership, source position and short expansion without writing the 48 B record. Undefinition or shadowing can end the lifetime. Any observer of the general form has to test the tag and restore it exactly once.

The representation adds no array or startup pass. Its gross avoided general-record stores are `48 × (packed − inflated)` bytes. Compare this with the net store change in the trace and page counts. There are new dependent tag checks in the readers. The first full expansion pays restoration. Command-line definitions, predefines, persistent state and dependency captures have exact eligibility restrictions. The additional observer discipline is the main risk, especially for dynamic lines, new full-record readers and growth. On large files where definitions are used repeatedly there may be little benefit. On tiny files that enter large headers the difference can be substantial. [Ordinal](patches/ordinal.diff) combines the compact state with vector publication and guard intervals, so even the rectangular 48-byte stores in a streak disappear where safe. It measures the interaction in one compiler. Gains from the components cannot be added.

### A second dictionary for unread names (`catalog`)

[Code](lab/catalog.h) · [integration](patches/catalog.diff) · planned `directory.tsv` · Price `catalog`, lex, names and expansion

Remove the assumption that a new definition must write its key into the general identifier table. For a run of ordinary definitions, first prove absence. Check the original set and its spare capacity, special names, possible predefinitions, finite ID space and the new directory. A short key or medium key of at most 24 bytes may take the next real ordinal but live permanently in a 2,048-entry directory of 16-bit IDs. The source bytes and existing length and offset columns are its key. A slot never evicts. Conflicts take the general path. This version also uses the compact general-record representation in `defer`.

The directory needs 4 KiB on first use and must be cleared on reset. It saves writing a 16 or 32 byte dictionary entry for each success. There is still an original set probe, the definition scan, real membership and ID publication. On an ordinary miss the extra chain is hash → slot → ID → length and offset → exact spelling. Even an unrelated name in a huge body may now need to probe for a possible definition. Writing few entries per initial page can make this attractive in tiny files, while a large stream of new names can make it very expensive. The important denominator is **all miss probes**, including names that never hit this dictionary. Warm list state with persistent or replay dependencies is outside the experiment.

### One declaration, no published table rows until lookup (`pending`)

[Code](lab/pending.h) · [integration](patches/pending.diff) · planned `pending.tsv` · Price `pending`, lex, names and expansion

Start again from main. Put a whole pending declaration in one SIMD store. It contains two reserved 16-bit ordinals, a source offset, a payload and a tag holding a negative hash test, name length, kind, body length and pending bit. This time there are 1,024 slots of 16 bytes, 16 KiB in total. The declaration is effective at the directive, including for the early Bloom test. Reserving IDs preserves order and exhaustion checks. A successful spelling lookup has to verify the source bytes and **publish before any ID escapes**. Install both directions of the links, offsets, lengths and normal macro state once. Keep the directory entry even after undefinition so subsequent definitions see the same name.

The tag rejects most misses without a dependent length load. A hit can require the entire original publication path. Both versions spend branches on eligibility, vacancy and exceptional names. Reset and code size count against small inputs. Contention and long-lived tables threaten large ones. The pending version also makes a formerly read-only lookup mutate the engine. A production design would require a distinct read barrier and a full audit of bulk readers, iteration by ordinal, snapshots, push/pop, dependency tracking and diagnostics. The [late lookup tests](tests/late.tsv) cover deliberate slot collisions and changes in visibility. `key_B_per_pp` in the reach tables counts just the gross avoided key writes, `(16 × narrow + 32 × (accepted − narrow)) / pp`. It gives no credit for deferred records and takes no deduction for the directory, additional lookups or later publications. Use the actual net traffic and timings for a decision.

## From syntax to effects

### Bulk binding, type checking and production (`stripe`)

[Code](lab/stripe.h) · [integration](patches/stripe.diff) · planned `column.tsv` · planned `single.tsv` · Price `stripe`, body

This is a small compiler inside the larger one. At a legal statement boundary, 64 kinds produce masks for four combinations of ordinary and member lvalues and rvalues. Accept up to eight adjacent assignments, including integer literals, `.` and `->`. A suffix such as `member = x;` inside `s.member = x;` must never become an independent statement. The algorithm intersects the proposed starts with preceding terminators and cuts the span at the first discrepancy. Compress operand offsets and transposed flags. Perform masked vector lookups of bindings, types and validated member entries. Compute displacement, load, register and store choices, interleave their operation words and compress the resulting output. Only a proven prefix retires. There is no expression parser, postfix stack or separate type walk on a committed row.

Crucially this is parallel *compilation* of neighboring statements on one thread. The generated loads and stores **stay in source order**, including when references alias or an earlier assignment updates a pointer used by a later one. It is unsafe to reuse a loaded program value on the basis of an identifier match. The test corpus includes both dependencies. A type, width, address, capacity or binding refusal returns the first unresolved statement to full C. The prototype needs the existing binding and member tables, a 64-byte kind window, masks and two operands of two 256-bit vectors plus one 512-bit vector each. There is no sorting pass or per-function arena. The chain runs from shape masks through operand gathers to member gathers and compressed output. Multiple lanes can hide latency within a group, but the next group still depends on the first failure.

This changes the cost of **consecutive eligible work**, which is very different from the frequency of assignments. Tiny wrappers can have no such run. Long functions can also interleave calls, tests and declarations between assignments. The primary version requires two syntactic matches before type lookup. A separate count allows a single row. The count of covered body positions uses the *accepted* prefix after checking types. Every extension to the grammar has to earn its guards and its duplication of semantic and ABI rules.

### Contract a reduction into its predecessor (`circuit`)

[Contraction](patches/edge.diff) · [rules](patches/rule.diff) · [joint](patches/circuit.diff) · [table generator](lab/rulegen.c) · Price `circuit`, body

One variant contracts a left operand, operator, simple right leaf and known following precedence into one reduction. It avoids putting the intermediate state on either stack or decoding the new leaf at the top of the interpreter. It cannot cross pending higher precedence, unresolved closing parentheses, post-fix actions, short circuits, a spill or capacity limits. Control now depends on a lookahead, an eligible binding and the precedence comparison. Failed contraction is a branch and some extra work on the original critical path.

A second version compiles an operator, two operand type classes and one value form into a semantic action word. Ten classes for each operand, four forms and sixteen slots give `10 × 10 × 4 × 16 × 4 = 25,600` bytes. The table contains general C and x86 rules. It is independent of every program. Dependence on a chain of masks and comparisons becomes a dependent load. Assignment still needs the required value conversion, register form and result-use checks. Arithmetic still has exceptional pairs, immediate and register restrictions. These are not speculative loads through unknown pointers. The combined experiment checks whether contraction hides enough latency to pay for the table. The component-only trials also give actual changes in instructions and misses. All units share the read-only table but each fresh process incurs first touch. It competes with the dictionaries, stack and tokens in a 48 KiB L1D. A new target or a change to the value representation requires regenerating and revalidating the rules.

### One continuation stack (`frames`)

[Representation](lab/frames.h) · [machine](patches/frames.diff) · planned `tally.tsv` · Price `frames`, body

Collapse the value and operator stacks into a chain of paired records. The record restores the preceding operator and carries the waiting left value. A unary operation has no such value. The operation itself determines the next action on pop. There is no need to maintain a second complete view of waiting values during a normal reduction. Short-circuit and conditional records retain their cold metadata. Before a helper which observes liveness, reconstruct the ordinary slots for that point by walking the pending chain. Calls, indices and statement expressions are especially important here. The checked build verifies that the chain supplies exactly the required number.

The frame is 16 bytes, 64 records per evaluator invocation. The compiled evaluator reserves about 1,200 bytes including its own bookkeeping, compared with about 160 for main. A shallow expression touches little of that area. Recursive, deeply parenthesized code can soon multiply it. A pop now has one joint address and the branch to distinguish the frame shape. An observation can have several dependent restores. Capacity, nested control, aliases and helpers which inspect liveness are the maintenance risks. There is no initialization per file. A tiny file with one call can exercise the whole mechanism.

### Use the machine call stack as the parser (`descent`)

[Parser](lab/demand.h) · [integration](patches/descent.diff) · planned `stairs.tsv` · Price `descent`, body

A distinct recursive precedence parser implements the whole ordinary expression walk for 0C. The return site selects the pending reduction. Pass the waiting volatile-register set and operand depth by value. Ordinary pending values do not need an engine stack. A call publishes a mask. Short-circuit values still need control slots. Returning an already scanned operator with the cursor prevents repeated lookahead through many levels. The control machine is new, with the C actions for atoms, conversions and reductions taken from the common source. This preserves the constraints that the pending result, side effects, diagnostics, spill slots and call ABI impose. The optimizing reader is unchanged.

A return-address predictor can track regular calls. Branches selecting a leaf, postfix, prefix, short circuit and reduction remain. Return addresses and saved registers require stack traffic even in shallow cases. The recursive entry costs 192 bytes in this build, including six saved registers, 136 bytes of locals and the return address. Multiply by the highest concurrent call count for a lower estimate of evaluator stack use excluding helper calls. [Checked mode](CORRECTNESS.md) compares incremental liveness with an independent value stack. A file with few bodies does little extra work. Deep alternating expressions can overflow the return predictor well before exhausting the software limit. Keeping two C parsers synchronized would be expensive.

### Predecoded operator column (`plane`)

[Code](lab/plane.h) · [integration](patches/plane.diff) · planned `dispatch.tsv` · Price `plane`, structure and body

Change the terminal alphabet consumed by the parser. Emit a word per token in the structural pass, containing its kind and exact operator action including postfix sentinels. Four vector permutations and stores in groups of sixteen use small resident rule vectors. A load indexed by the cursor can now overlap the kind load, removing the dependency on kind before a table load. The kind still has to agree, because the parser can temporarily insert a sentinel or operate on a different tile. Escape on a mismatch. A disjoint, otherwise dead PP column is available in the sequential reader. No extra allocation, but 256 B of stores per 64 positions, including unqueried ones. The bytes written per direct answer are a better budget than assuming one answer per input token. On main this structural work can touch far more tokens than the evaluator does, particularly in large declaration tables and repeated header work.

An apparently cheaper [single-column version](patches/slot.diff) reused punctuation payloads. I rejected its destructive mode after it lost the correct line number on a diagnostic. Testing for blank slots first preserves offsets but leaves little work to eliminate. The second column trades a cache cost for lifetime safety. Any change to double-buffering, pipe mode, nested units or the action alphabet needs an invalidation audit.

## Machine-code production

### Generate instruction heads by vector lookup (`words`)

[Generator](lab/emitgen.c) · [consumer](patches/words.diff) · Price `words`, encoding

Use a generated read-only array mapping six opcode bits and both four-bit register indices to a 32-bit physical x86 instruction head. A sixteen-lane gather replaces the register field, opcode and initial prefix construction. Width, REX suppression, odd encodings, immediate narrowing, displacement selection, control and byte compaction are still dynamic. There are 16,384 words or 64 KiB, larger than L1D, but the observed addresses are concentrated. [coverage.tsv](tables/coverage.tsv) counts distinct 64-byte lines per TU using the indices themselves. This ignores replacement and conflicts. The gather lies between reading an operation and its narrowing and packing. The table removes arithmetic and adds no learned data. It has no per-file build cost. Cold, short translation units have little time in which to recover the first line fills. Correct changes to ISA tables have to propagate into this generator, especially odd registers and prefix-sensitive byte widths.

### Make the producer emit physical x86 (`packet`)

[Producer](lab/packet.h) · [direct and mixed paths](patches/packet.diff) · planned `seal.tsv` · Price `packet`, file scope, body and encoding

A slot now contains either bytes fixed by the producer or a deferred operation. For resolved cases, form physical REX, opcode, ModR/M and payload **where the operands become known**. Byte 3 contains length and prefix suppression. The entire slot stays eight bytes. No pass to decode such a slot again is required. Sixteen resolved slots need only length masks, byte compaction and position accounting. A mixed group masks physical lanes out of the ordinary decoder and blends their bytes back before packing. Controls, relocations, late null tests, raw records, SIB exceptions and late frame decisions must keep working. In particular a physical byte must never appear to be a jump marker. The generic machinery and its capacity checks stay inside the compilation.

This is why the fraction of closed **groups**, not just the fraction of ready operations, matters. No additional pass or file initialization is necessary. A tiny partial group may have the old decoder plus all the early producer work. Per-emission branches and a possible dependent lookup into the same 64 KiB table as `words` compete with the simple stores on main. A scalar emitter that writes directly to a final growing section would also need a solution to late lengths, displacements and prefix choices. [The independent byte test](CORRECTNESS.md) exercises the producer in addition to the complete projects.

## A compiler organized around the first physical pages

[Residency census](lab/census.h) · [pages](tables/pages.tsv) · Price `initialization`, driver remainder and kernel

The usual list can amortize initialization. A cold process has one chance to get its data into memory cheaply. In particular a hot array packed by itself into a 2 MiB page can coexist with dozens of separate faults for the root and a sparse secondary table. The choice is which concurrently used objects should occupy the same first mapping, which rare ones belong out of line and which should be ordered by first use. These are **zero-initialized, process-private** changes to the CLI. There is no saved engine, learned hot set, precompiled input or state inherited from a preceding process. They preserve actual table growth and all normal failure paths. A request for a huge page is advice, not a precondition for correct code.

The main CLI already makes a single-input size and include classification. The tiny tier has no explicit includes and no header hint. The medium tier includes cases with a header hint. Its denser subset starts at 16,384 primary bytes. Large files, unity builds and native lists have different allocation paths. No variant tests for project names. The placement cost is the first touch of each backing page, plus code and data alignment, any new address indirection and growth. SIMD on a bulk zero-fill does little for a page the process never needed.

| Experiment | Memory contract | Failure test |
| --- | --- | --- |
| [vault](patches/vault.diff), [bank](patches/bank.diff) | Place the CLI engine and the medium initial tables in a 2 MiB aligned ELF zero-fill region. Put sparse labels and member sets in ordinary pages. The former preserves the original 0xe00 offset within the page, the latter starts the engine at zero. | Separates root offset from reserving a shared first page. |
| [drawer](patches/drawer.diff) | Retain 0xe00, extend the new layout to tiny files and use base pages there. The engine is still the ordinary structure. | Members hashed all over their sparse page range can lose most of the benefit. The hard case is a small primary file with many aggregate types. |
| [folio](patches/folio.diff) | Add 8,192 two-byte locations pointing from a logical member hash bucket to its permanent physical slot. Allocate used sets in first-encounter order. A 16 KiB logical directory can keep 512 KiB of member sets sparse. Never move a used set. Keep the existing overflow behavior. | Two dependent lookups, a first-insertion branch, dirty tracking and physical versus logical undo. Dense hits in a large member table may be slower. |
| [window](patches/window.diff) | Reserve a 198 MiB sparse zero-fill image for the main source area, root, primary tables, ordinary tile and header arena. Route header allocation around tile storage. The virtual reservation is not the RSS. | Changing the engine's offset also changes many code addresses and displacements. The extra code can cost more on very large files than the fault savings. |
| [arch](patches/arch.diff) | Move the large dependency lists and constant stack out of line. Put the first 320 KiB of the actual tile, including the first structural arrays, at the end of the root page. Start both name tables at 128 sets for tiny and 1,024 sets for medium units. Use the same growth path. | Headers in tiny TUs can force growth. Placing the remainder on small pages can be a loss on dense units. |
| [duet](patches/duet.diff) | Fit the entire structure and tile into 4 MiB aligned to a huge page. Ask for two large pages for dense input, one for ordinary medium inputs and neither on tiny files. | A second full mapping has to be worth its population and zeroing costs. |
| [sleeve](patches/sleeve.diff) | Use the tile prefix and ordered buckets on tiny and ordinary medium files. Retain the original table capacities and dense tile backing on the denser inputs, with the large cold arrays still out of line. | A size hint can be wrong, especially on a small main file with dense includes. All capacities, overflow, alignment and page-policy fallbacks have to remain correct. |

The census samples process faults at three stages and one residency vector per array after compilation. A huge page can make all of its 512 subpages resident with one fault. Arrays on the same mapping overlap. Summing `mincore` counts across arrays would give meaningless process totals. The matched trials use the parent's whole-child fault and RSS counts independently of the census.

## The combined test (`relay`)

[Complete overlay](patches/relay.diff) · [independent list overlay](patches/strelay.diff) · Price `relay`

What if changing isolated interfaces only moves work to the adjacent stages? This build joins the size-sensitive initial layout, direct events where legal, horizontal masks for conventional input, compact definition ranges, conditional intervals, predecoded actions, columnar typed assignments, contracted reductions, generated semantic rules and physical output packets. The components consume one another's real outputs. The ordinary general path is present throughout for the cases that need it. The chip still has one instruction front end and one 48 KiB L1D. The 25,600 B action table and 65,536 B x86 table alone total 91,136 B before counting a single token, name or binding. Their active fractions matter. Even a data path with fewer stages can have more user instructions, more branches, more page touches and a longer dependency chain.

This is a test of interaction, not a sum of local deltas or the best imaginable compiler. It also exposes a substantial engineering cost. There are now several representations of a name, a binding, a macro and a partially final operation. All transitions, including a refusal after a valid prefix, have to be maintained under new diagnostics, language features and target changes. A small subset win cannot justify this amount of duplicated compiler logic.


## Can the working set include input bytes as well as tables?

After the first layout tests I split three effects apart. They were competing with each other even when all builds used the same first-page policy. The [binary sizes](tables/images.tsv) give another check on one of them. Sizes include static runtime code. Code padding and the large virtual reservation are separate columns.

1. [Inset](patches/inset.diff) keeps the 198 MiB sparse layout of window, including the first 96 MiB of address space for the main file. The driver now addresses the engine relative to a symbol at the header boundary. The linker places a separate zero-fill reservation ahead of it. The CLI checks adjacency before using this layout. A very large constant field offset inside one C object had caused extra instruction sequences to appear even in the expression walk. In unpadded window, the expression and function-body entries grew from 4,176 and 3,024 bytes to 4,679 and 3,361. Inset restores those sizes. Whole .text falls from 1,848,697 to 1,784,633 bytes. Check whether eliminating this extra address computation restores performance on large units. No header layout or compilation work saving is credited to this change.
2. [Region](patches/region.diff) uses the separate address, an ordered member directory, cold dependency and constant storage out of line, and a **separate full tile**. The first 2 MiB at the header boundary contain the root, name sets including the secondary table, other initial tables and initial header bytes. In the medium layout 1,871,168 bytes precede the header text, leaving 225,984 on that page. It can spill normally. The two primary table sizes are 128 sets for tiny and 2,048 for medium, with the original growth and full-capacity paths still present. The virtual reservation falls to 194 MiB. The [list control](patches/stregion.diff) isolates effects in commands that cannot use this single-file policy. The object producer sees the same source offsets relative to their own file starts. Synthetic source locations and file transitions still need testing.
3. [Ridge](patches/ridge.diff) spends 320 KiB of the first page on the tile, reduces the two ordinary medium tables to 1,024 sets each, and returns the long-name secondary table to sparse pages. Header allocation skips from the start of the tile to the 4 MiB boundary if necessary. The 198 MiB reservation leaves room for this. Dense files keep the separate tile. [Shelf](patches/shelf.diff) changes the long-name store too. The logical hash and comparison stay the same. A two-byte directory for each of 4,096 sets maps touched sets in first-use order. The first 256 sets live in a 16 KiB prefix and the rest fit in the original 256 KiB store. Missing read probes use an empty set. Reset has to clear exactly the used ranges and directory. This adds a dependent address and a choice of two locations. When the prefix is in use, avoid populating the same tile prefix twice. Long names, a tiny primary file including megabytes of declarations and dense files that just cross the threshold can reverse the tradeoff.

These are proposals for the command-line process on this particular ELF host. Linker sections, alignment of a large reservation, sparse mappings, page policy, C pointer provenance across the storage, lifecycle and the possibility of a second live engine are issues for a production version. Zero-fill memory still costs page-table and population work. A clean implementation should own a single allocation with an explicit size and alignment contract, checked ranges and an ordinary-page fallback. An experiment that moves an object relative to an anonymous reservation establishes no portable guarantee. All three are priced with the same initialization domain as drawer. Changing page residence may also affect any subsequent stage. The first-touch counts and kernel cycles are the tests for this mechanism.

## One owner for a file and its working memory (`berth`)

Region depends on the linker keeping two large zero-fill areas adjacent. That made it a useful layout test and a poor interface for a library. [Berth](patches/berth.diff) instead reserves 196 MiB once, takes an aligned 194 MiB slice and offers this fresh memory to the engine during construction. The zero-fill guarantee comes from the kernel. A regular one-input command can read its first bytes straight into the final source slot. The loader skips a self-copy and avoids repopulating those pages. Large files still use the existing file mapping. Dynamic growth, new files, output, error reporting, the separate work tile and all phases of compilation remain. The caller owns the mapping. The engine cannot unmap it while returning an error through its own embedded state. Success releases it at process exit as before.

This keeps Region's member directory and medium-page dimensions. On this ABI the 424,000-byte engine starts 3,584 bytes into the header area at 96 MiB. The small and medium initial allocations, including the root, end at 1,625,408 and 1,871,168 bytes respectively. In dense medium mode a separate work slab reduces this to 1,534,272. A large or unity unit uses the original static root and borrows just the source space. A failed reservation, special input, manifest or batch follows ordinary allocation. There is still a static fallback and a 65,792-byte prebuffer. A new process pays for an early mapping and advice even if the later read fails. Eager advice and an extra indirect root may outweigh copying one or two cache lines. Active pages and errors matter more here than nominal reservation size. Use [the page census](patches/mcberth.diff) and [the independent list driver](patches/stberth.diff) to separate these effects.

`separate` disables the early direct read and uses the same allocation. `adrift` forces the no-reservation branch of the same source. They are controls for attribution. The latter does not simulate failure of subsequent ordinary allocations. No input survives between invocations. All three builds must distinguish short reads from complete input exactly as main does, keep the terminator pad, avoid copying a buffer onto itself, and leave the first 96 MiB for source growth. The short identifier set sizes still differ from main in the folded modes. Collisions and newly live headers compete with the root. The [boundary and manifest checks](CORRECTNESS.md) exercise these risks. Hard-coded offsets need size and alignment assertions, tests of fallback paths, and an explicit lifetime contract before any use beyond the command driver.

## Can storage encode more of the compiler state?

### Give every column an address before seeing a name (`atlas`)

[Storage and access](lab/atlas.h) · [integration](patches/atlas.diff) · Price `atlas`

Indexing a binding by its ID normally needs an engine pointer, an array base and the position in that array. Separate the **logical** capacities from storage. Reserve all 17 columns in one zero-fill symbol. In a non-PIE x86-64 executable a hot access can be an index plus a link-time displacement. There is no separate per-cell dispatch. Existing vector and bulk code can use the engine's aliases of the very same arrays. The `pointer` control changes just the scalar accesses back to ordinary engine-relative pointers, with the same storage. A third build checks pointer identity at each converted site.

The space is `131072 × 44 + 32768 × 76 + 17 × 192 = 8,260,800 B`. The padding distributes power-of-two arrays over cache sets. The first initialization requests small pages. Only touched lines have to become resident. Growing a table leaves positions in place, clears logically dead entries and advances the capacity. The relocation array can still move separately. Reinitializing this CLI image must really clear it. A second simultaneous engine needs a different addressing scheme.

The dependency from a name to its ID and from a binding to the next semantic choice remains. An immediate displacement consumes code bytes, and per-column sparsity can cost faults in a one-function file. Pointer hoisting already makes the first load free in some loops. The expression evaluator shrinks by just six bytes. The removal of *all* name, expansion, declaration, body, driver and kernel costs in the model deliberately gives far more credit than the addressing change could earn. The proof burden also extends to every new table, reallocation and non-CLI build.

### Let the parser reuse the interner's storage (`hinge`)

[Layout](lab/shape.h) · [integration](patches/hinge.diff) · Price `hinge`

The queues of short, medium and long spellings, the integer queues and lookup scratch are dead when an expanded tile receives its structural masks. Its structural summaries are dead by the time the next fill needs lookup scratch. Alternate the two in a union. Compute the bases of all nine syntax arrays from the **actual** expanded length at the handoff. The ordinary token arrays still survive the handoff. A separate lazy tile keeps the full-capacity layout for nested slices.

For an expanded length n, set k to the ceiling of n/64. Each of seven masks takes `8 × ((k + 15) & ~7)` bytes including a terminator and vector padding. Each of two depth arrays takes `64 × (k + 1)` bytes. Together they need 12,352 B for 4,096 positions, 24,128 B for 8,192 and 754,240 B at maximum. With alignment, the complete tile changes from 2,375,552 to 2,335,872 B. The point is **fewer distinct pages for short units**. The first touch of a long array, all structural operations, the cost of the new base computations and possible extra loads from consumers still exist. The checked build verifies bounds, terminal words and canaries in unused tails. A parser that suspends a tile while interning on the same tile would violate the lifetime contract.

### Allocate by both time and position (`weave`)

[Combined layout](patches/weave.diff) · [independent list](patches/stweave.diff) · Price `weave`

Place that union and its metadata directly after the header space in region. On ordinary small and medium units the first 64 KiB of the tile share the end of the same 2 MiB page as the root, name sets and initial headers. The union starts at tile offset 8,384. Its masks and depths therefore fit through **19,520** positions, using the formula above. The kind and data buffers live farther on. A dense tile uses its own backing. The smallest units use ordinary pages. On overflow, new headers can jump over the tile to the 6 MiB boundary. A header may never straddle the gap. This keeps all 192 MiB of source arena capacity in a 198 MiB sparse reservation.

With an ordinary medium floor of 1,871,168 B this leaves only 160,448 B of header space before the tile. The input corpus tests both sides of that trade. In the [cold work records](data/cold.work), 1,334 of 1,336 musl units, 219 of 220 c-testsuite units and 23 of 33 Lua units have at most 19,520 pp positions **in total**. But 14 musl, eight c-testsuite and all 33 Lua units used more than 160,448 B above their initial floor in the [region census](data/mcregion.pages). Those counts describe the input and the comparison layout. The classifier, possible multiple fills and different actual floors determine residency. Smaller working sets must also pay for displaced header space, pointer loads and branch and text changes. A large implicit file, a line splice hiding an include or a nested expansion must still work. See the [capacity tests](CORRECTNESS.md#when-the-primary-file-lies-about-its-size).

Reproduce [the structure sizes](tests/structures.txt) after [building](BUILD.md) from the experiment directory.

```bash
mkdir -p testout
for tag in ../buster atlas hinge weave; do
    cc=../buster/tools/wavefront/wf_cc.c
    if test -f "$tag/tools/wavefront/wf_cc.c"; then cc="$tag/tools/wavefront/wf_cc.c"; fi
    log="testout/layout-${tag##*/}"
    clang "${zen[@]}" "${flags[@]}" -I"$tag/src" -I../buster/src -I../buster/tools/wavefront -Ilab -Xclang -fdump-record-layouts -fsyntax-only "$cc" >"$log"
    echo "$tag"
    awk '/0 \| (struct )?(WfTile$|WfEngine$|UnitWindow$|AddressSpace$)/{inrecord=1;print;next}
        inrecord && / (shape|intern_id8_idxs|kind_buf0|primary|tile|paren_depth)$/{print}
        inrecord && /\[sizeof=/{print;inrecord=0}' "$log"
done
```

## External check on one-pass compilation

TinyCC is useful because its architecture and implementation grew independently. Its lexer and preprocessor hand tokens to recursive descent. It builds expression values on a stack with associated register and lvalue state, emitting target instructions and fixups during parsing. That can avoid a full token tile, an AST, a separate IR walk and much of the late encoder. It retains serial token consumption, scoped symbol lookup, type conversions, calls, register spills, branches, relocation state and ELF output. Cold processes load a dynamically linked executable. Maintenance of the target emitter, C dialect and ABI support is part of the cost.

I ran the environment’s [TinyCC 0.9.28rc](data/tcc.sha) on the same core using the same source, include arguments, defines and object destinations plus its `-B` support path. Its entries in [tcc.tsv](tables/tcc.tsv) are raw medians, without layout controls. Costs use the **Wavefront workload** as a normalization. A different compiler can expand different headers, choose different language features and emit different objects. No equality claim or ranking credit is possible.

| Project | Main ms | TinyCC ms | Time ratio | MB out | c/ref B | c/ref pp | I/ref pp | Miss/ref pp | Peak KiB |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| sqlite3 | 8.995 | 35.201 | 3.91 | 2.062 | 19.14 | 283.4 | 700.5 | 2.98 | 12936 |
| shell | 3.418 | 11.255 | 3.29 | 0.793 | 23.79 | 313.2 | 799.3 | 2.71 | 11696 |
| lua33 | 7.767 | 43.906 | 5.65 | 0.687 | 161.96 | 438.7 | 1047.9 | 4.40 | 11696 |
| ctest220 | 2.460 | 33.421 | 13.59 | 0.435 | 338.19 | 2127.7 | 6063.8 | 14.67 | 11696 |
| cold lua33 | 27.797 | 55.881 | 2.01 | 0.687 | 22.47 | 559.3 | 1057.7 | 5.26 | 5348 |
| cold ctest220 | 34.209 | 89.438 | 2.61 | 0.435 | 49.85 | 1952.1 | 2144.6 | 14.98 | 3876 |

The four other projects fail preflight. Musl's [x86-64 fabs assembly](data/tcc.musl1336.gate) needs a constraint it rejects. [RAD Debugger](data/tcc.raddbg.gate), [radbin](data/tcc.radbin.gate) and [the linker](data/tcc.lnk.gate) reject the compiler in a preprocessor check. I did not spoof another compiler or remove these cases. SQLite emits 2,062,258 bytes versus 1,569,952 and retires 700.5 versus 152.5 user instructions per reference pp position. A shorter pipeline in this example does not produce a faster compiler. This comparison says little about what a different, vectorized one-pass implementation could achieve.
