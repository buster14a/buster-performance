# Independent C lowering from a file-scope checkpoint

**The standalone experiment produced byte-identical objects from independently lowered C bodies on all three targets.** It uses the unchanged single-definition emitter at [560d650c9](https://github.com/buster14a/buster/tree/560d650c9f636f49f7e87ac10687f62c8c5779d1) and the [pinned RAD inputs](observation/README.md#reproduce-the-object-study). The publisher finishes the candidate before the reference compiler enters a single deferred body. One body runs at a time in a private Linux copy-on-write image. There is no thread pool, shared compiler mutation, new default compiler path or clock measurement.

| Evidence | RAD Debugger | radbin | lnk |
|---|---:|---:|---:|
| Retained / check-only bodies | 2,293 / 8 | 558 / 8 | 1,592 / 4 |
| Predicted from names / discarded beyond checks | 2,353 / 52 | 608 / 42 | 1,652 / 56 |
| Retained or check-only jobs missed | 0 | 0 | 0 |
| First-use named requests accepted / duplicate requests | 2,392 / 7,971 | 576 / 1,136 | 1,626 / 3,853 |
| Private symbols without file-name identity | 350 | 201 | 43 |
| Symbol references rebased to a different index | 23,424 | 4,863 | 7,472 |
| Whole ELF bytes | 7,559,896 | 1,050,976 | 1,618,528 |
| Full-object comparisons across orders and tile sizes | 21/21 | 21/21 | 21/21 |

The seven orders are on-demand at the cursor, transitive name discovery order, its reverse and four reproducible permutations of that order. Each runs with tile targets 4,096, 24,576 and 49,152. The same pinned inputs, working directory, target flags, `__DATE__` and `__TIME__` are used in each pair. The matrix log gives the per-run hashes. Each result is checked against the ordinary `buster-cc`, including the complete section headers, ELF symbol order, relocations and unwind data. The [previous experiment](observation/README.md) independently re-encoded operations obtained from the serial lowerer. Those tests are separate from these 63 C-lowering trials.

## The stock traversal

The later revision merged [#6564](https://github.com/buster14a/buster/pull/6564). The [single-definition routine](https://github.com/buster14a/buster/blob/560d650c9f636f49f7e87ac10687f62c8c5779d1/src/buster/compiler/lower.c#L37779-L37933) now has enough information to run one body, including parameter parsing, pack state, original source clock and alignment. The [existing traversal](https://github.com/buster14a/buster/blob/560d650c9f636f49f7e87ac10687f62c8c5779d1/src/buster/compiler/lower.c#L37955-L38307) uses a hash from interned names to definition indices plus two ready bitmaps in reusable scratch space. Reuse its eligibility rules and keep publication authority with the coordinator. Speculative results only suggest future work.

| Actual fast-walk evidence | RAD Debugger | radbin | lnk |
|---|---:|---:|---:|
| Stored definitions / hash lookups | 8,556 / 2,392 | 6,861 / 576 | 7,777 / 1,626 |
| Hash bytes / both ready bitmaps, bytes | 65,536 / 2,144 | 32,768 / 1,728 | 32,768 / 1,952 |

The [capacity calculation](https://github.com/buster14a/buster/blob/560d650c9f636f49f7e87ac10687f62c8c5779d1/src/buster/compiler/lower.c#L38018-L38041) rounds twice the definition count up to a power of two, then uses two bytes per entry. The adjacent 32 KiB comment underestimates the RAD Debugger hash at this pin. These are storage sizes, not new page-fault counts. Do not retain the reused scratch across a tile refill. Account for the scalar paths for small pools, C99 inline definitions, duplicate names, assembly names, missing capacity and the check-only tail. A new untagged undefined function can require a refresh on both sides of the cursor.

For single-tile inputs, bodies may be offsets into `main_tile->kind_buf0` and `data_buf0`. Keep those arrays pinned until readers finish, mask the lazy parameter offset, and never rely on a worker's current parsing tile as a stable source. The [inventory](observation/graph.h) handles both representations. The assembly-rename fixtures exercise ascending single-tile storage with 65 definitions and descending packed storage with 104. Each used the scalar fallback. At both 4,096 and 49,152 targets the objects matched and linked outputs agreed with Clang (`503 551 423` and `474 639 239`).

### Follow-up on the review of #6564

The [review](https://github.com/buster14a/buster/pull/6564#issuecomment-8131539783) asked for direct evidence that a new untagged external reference during a fast walk refreshes both ready sets. The [new fixture](observation/fixture/refresh.inc) has no initially renamed definition. Only when `emit` runs does a block-scope `extern` introduce `block_target`. That same body also discovers previously unnamed definitions on either side of the cursor.

All 24 cases matched the exact first parent `e03e5b4b8`, the merge `560d650c9`, the instrumented build and the independent publisher. They cover 63/64/65 definitions, two directions, two tile targets and default/hidden visibility. The linked program printed `2 7 62`, matching Clang. Sorting symbols by address gave `emit forward last bottom` ascending and `last emit bottom forward` descending. The hidden symbol stays hidden. A private block-scope rename appends string bytes, so the merger now allocates spelling storage in first-use order and rebases new name offsets. A newly interned private attribute spelling is allowed only if its ID stays out of referenced symbols and dead names. Ordinary new interned identities that escape are unsupported.

[Clang basic-block instrumentation](observation/branch.c) and GNU `addr2line` recorded the hits at [lower.c lines 38157, 38167 and 38171](https://github.com/buster14a/buster/blob/560d650c9f636f49f7e87ac10687f62c8c5779d1/src/buster/compiler/lower.c#L38149-L38177). All eight 63-definition controls recorded zero. The other 16 cases each entered refresh once. In ascending order they set two bits in the current pass and one for the next. In descending order they set one in each. A count of calls to the hash lookup helper alone would miss this path. This follow-up stays in the research fixture suite.

## What the proof actually does

1. **Freeze.** At entry to the deferred walk, the instrumented driver copies the already-emitted prefix, reads the stored definition inventory, and checkpoints the process. The [checkpoint driver](observation/seal.h) keeps the reference compiler blocked. Only the private experiment may prepare declarations. It starts without a recorded job list, serial body operations or eligibility edges. The test rejects shared ELF output mappings and the tile pipeline.
2. **Dispatch.** A lexical closure seeded from actual roots and forced names is deliberately speculative. A [private invocation](observation/collect.h) lowers a body with its own local scopes, cached types, symbol tables, section buffers, undo state and labels. It reports its detached effects over a pipe. The caller collects and reaps each child before starting another. Linux supplies the isolation, including for transient writes. This deliberately pays for a full engine image and repeated process creation.
3. **Choose the next definition.** A [separate coordinator](observation/isolate.h) walks eligible IDs in the actual direction and wraps at the end of a pass. It adds targets from undefined symbols returned by the accepted definition. Check-only work runs after retained work. Those effects stay out of the object. A missed hint can run at the cursor. An error in required work fails this bounded test. The complete reference order, including checks, is compared only after the candidate has been sealed.
4. **Publish.** The [merger](observation/merge.h) distinguishes already committed identifiers from function-owned objects. It assigns new indices in first-use order, preserves the visibility of earlier requests, then defines the current function. It copies private text, literals and data, moves local symbol values, resolves local references, and adjusts ordinary, TLS and data relocations. The stock ELF writer folds eligible local relocations and emits unwind data after layout.
5. **Verify.** Compare all text, data, read-only data, symbol entries, ordinary and TLS relocations, data relocations, section extents and function order with the serial compiler before its ELF step. Compare the candidate ELF held in memory with the ordinary ELF and the six independent encoding replays. Compare the files from the ordinary production driver and both outputs of the observer. No serial bytes are substituted if comparison fails.

The per-job traces for RAD Debugger, radbin and lnk record the actual commit order. `check` marks discarded error-check work. `requests` includes private self names and local statics. `accepted` counts net appended symbols. The shuffled rows are compared across runs. Check-only pass numbers restart when the check-only wave starts.

## Three failures that affect the design

**Pending TLS entries change the code, even when declarations agree.** Fresh isolated lowering initially made `ui_push_squish` 431 bytes. The serial body was 452. All other retained functions matched in size and text. At position 825, definition 8170, the pending raw relocation buffer held 508 entries and this function needed ten more. [The 513th request](https://github.com/buster14a/buster/blob/560d650c9f636f49f7e87ac10687f62c8c5779d1/src/buster/compiler/encode.c#L1345-L1367) flushes operations before draining. [The prologue logic](https://github.com/buster14a/buster/blob/560d650c9f636f49f7e87ac10687f62c8c5779d1/src/buster/compiler/lower.c#L31906-L31949) can trim the frame only while that prologue is still buffered. The serial function retained three extra saved registers and their restores. The 21-byte difference propagates into later layout.

The coordinator carries forward pending raw entries, labels and fixup counts. It observes the private peak and reruns the two affected functions with occupied prefix slots, discarding those synthetic prefix entries on return. Definition 8044 crossed with 490 + 62 but stayed at 4,579 bytes. The predicted raw count is checked at every retained boundary. [A minimal reproducer](observation/fixture/tls.c) has only two retained definitions and repeats the difference, 252 versus 273 bytes. Omitting the carry must fail with exactly one text mismatch in the fixture and RAD Debugger.

**Visibility belongs to the first request too.** The ascending assembly fixture initially changed a hidden symbol's type byte from `0x22` to `0x02`. Naming the function privately gave it default visibility. The earlier undefined symbol already had hidden visibility. Preserve the existing non-default bits, as the [serial implementation](https://github.com/buster14a/buster/blob/560d650c9f636f49f7e87ac10687f62c8c5779d1/src/buster/compiler/lower.c#L4241-L4252) does. The [publication fixture](observation/fixture/publication.c) separately checks a weak alias, used root, recursion, shadowed tag, static data, indirect call and 128-byte function alignment.

**Padding depends on prior appends.** Repeating every possibly misaligned append wastes large bodies. For ordinary local statics [the offset helper](https://github.com/buster14a/buster/blob/560d650c9f636f49f7e87ac10687f62c8c5779d1/src/buster/compiler/lower.c#L1953-L1971) requests at least 16-byte alignment. The child tracks the largest local request. For supported sections where the first allocation is identifiable and all requests are 16 bytes, [the publisher](observation/align.h) replaces the leading gap once, shifting all values and offsets. Ordinary narrow fragments of read-only data move directly. A potentially aligned wide or long-double literal with an incompatible base is rerun. The bounded test rejects alignment-sensitive nested initializer shifts.

| Shuffled placement policy | RAD Debugger | radbin | lnk |
|---|---:|---:|---:|
| Conservative attempts repeated, including raw carry | 424 | 70 | 276 |
| Section rebases for initialized data / BSS | 31 / 16 | 6 / 2 | 14 / 7 |
| Remaining retries for literals / raw carry | 4 / 2 | 2 / 0 | 1 / 0 |
| Body tokens in repeated attempts | 18,221 | 6,730 | 6,419 |

`layout_mask` bits 1, 2, 4, 8 and 16 denote read-only, data, zero-fill, TLS zero-fill and raw-buffer replay. These are measured decisions in the lab. They do not measure scheduling or time. The separate [false-hint fixture](observation/fixture/discard.c) shadows the name of an invalid unreachable definition. The experiment privately encounters one failure and discards it. A more general driver must preserve the earliest required diagnostic even when a speculative job fails first.

## Which declarations should be shared?

[The preparation experiment](observation/refresh.h) compares a fixed file-end view with two ways of resolving lazy declarations. It runs **22 cases per input**. Each candidate passes the same complete object comparison. The raw table includes version counts, private and shared allocations, repeats and extra preparation. [The verifier](observation/prepare.c) cross-checks the records of individual jobs and declarations.

* In the **mentions** experiment, the predicted bodies vote once per distinct file-scope tag, a binding with a direct struct type, or a name with a lazy prototype. Before dispatch, resolve records with votes from at least the threshold number of bodies. Materialization can pull in additional types. Run the same shuffled permutation against this snapshot. Mentions can include shadowed tokens. The scan does not run C name resolution.
* In the **commits** experiment, privately lower at the cursor. Every K published jobs, the coordinator materializes original declarations whose lazy markers were cleared privately by those jobs. A new copy-on-write image supplies all following jobs. No preparation occurs for an unfinished final group. At K = 1 this repeats substantial work on the coordinator. A group size of 64 describes the refresh interval and says nothing about attainable parallel width.
* Threshold or interval zero disables preparation. Counts below cover original lazy rows used by accepted bodies, excluding discarded guesses and the first attempt of any layout replay. A prototype count is a cleared marker, including parameter-list parsing. Token weights use stored slice lengths. They omit costs such as parameter rebinding, type internals and cache fills.

| Struct records, private materializations + records resolved on the coordinator | RAD Debugger | radbin | lnk |
|---|---:|---:|---:|
| Fixed file-end view | 10,461 + 0 | 877 + 0 | 3,241 + 0 |
| Refresh every 64 commits | 1,737 + 835 | 486 + 274 | 1,381 + 522 |
| Prepare at least 16 mentions | 2,590 + 71 | 862 + 1 | 2,469 + 27 |
| Prepare at least 4 mentions | 1,373 + 237 | 510 + 56 | 999 + 171 |
| Prepare every match | 4 + 838 | 2 + 323 | 6 + 531 |

| Struct and prototype slice tokens, private + coordinator | RAD Debugger | radbin | lnk |
|---|---:|---:|---:|
| Fixed view | 390,808 + 0 | 19,719 + 0 | 99,875 + 0 |
| Refresh every 64 commits | 47,337 + 18,949 | 10,192 + 5,851 | 39,022 + 11,512 |
| Prepare at least 4 mentions | 27,412 + 7,255 | 9,948 + 1,418 | 20,588 + 4,504 |
| Prepare every match | 260 + 19,379 | 164 + 6,569 | 202 + 12,019 |

Repeated private work can be large. RAD Debugger's fixed view allocated 118,399 private fields. The four-mention case allocated 7,188 private fields and 1,917 during preparation. The four-mention scan still prepared 1 / 0 / 1 extra structs and 13 / 10 / 15 extra prototypes compared with the distinct rows used in fixed-view jobs. The all-match scan prepared 4 / 1 / 3 extra structs and 61 / 46 / 61 extra prototypes. See the RAD Debugger, radbin and lnk record profiles. Their row numbers are valid only at this exact pin.

A useful next test after approval is a guarded, selective preparation pass. Compare four mentions with the fixed and every-match controls on the real host, including preparation, verification and rejected work. Do not infer a timing optimum from these token counts. Protect declaration visibility for source-position changes. Keep diagnostics of speculative materialization private. A failure during preparation must discard its effects and continue from the unmodified checkpoint in the authoritative order. The current bounded experiment rejects changing clocks for this preparation study.

## Limits of this evidence

The checkpoint is a functional oracle for one unit at a time. It does not show that the engine fits a small worker arena. Declarations are isolated by address space. These runs neither price selective page copying nor exercise data races, concurrent readers, atomics, queues, wake-ups or ABA and lifetime hazards. File-scope names, source text and eagerly emitted objects are fixed before deferred lowering. New per-body type rows need no persistent global numbering here because nothing subsequently reparses the unit with those rows. This does not establish a general merge of C type identities or compatibility with persistent preambles.

The proof is limited to the supported layouts and successful compilations. It rejects unsupported sections, initialized TLS contributions, label-address data fixups, ifunc and nonfunction aliases, C99-only definitions in the independent walk, escaping new identifier IDs, unsupported dynamic alignment and the pipeline. Near the patch-capacity threshold it rejects the unit instead of guessing the buffered patch count. It tests a discarded failing candidate, without implementing general error recovery. Duplicate definitions, renaming already emitted symbols, eager prefixes with outstanding patches, unusual section identities or changed declaration assumptions need a safe serial path. Any future production work should use exact byte comparisons, including failed-work rollback and first diagnostics, across all current gates and both optimization levels. The normal compiler, release flags and default one-thread path were left unchanged.

The [separate negative driver](GUARDS.md) checks diagnostic order and absence of an output object on invalid fixtures. It does not extend the success path to arbitrary errors. The [bounded queue](WINDOW.md) exercises storage limits independently of parallel execution.

## Reproduce

Use the [earlier study setup](observation/README.md#reproduce-the-object-study) from the `observation` directory, including its pinned toolchain and headers. Check out the second compiler into a new directory. No source patches, benchmark hosts or helper services are required. The laboratory uses Linux `fork`, pipes and `waitpid`. It creates many short-lived processes in sequence. Allow space for intermediate objects. Run these commands from `observation`.

```sh
rev=560d650c9f636f49f7e87ac10687f62c8c5779d1
mkdir -p "$study/next"
git clone https://github.com/buster14a/buster.git "$study/next/compiler"
git -C "$study/next/compiler" checkout --detach "$rev"
make -s isolated STUDY="$study" SRC="$study/next/compiler" REV="$rev" OUT="$study/refs/sealed"
make -s preparation STUDY="$study" SRC="$study/next/compiler" REV="$rev" OUT="$study/refs/prepared"
make -s incremental STUDY="$study" SRC="$study/next/compiler" REV="$rev" OUT="$study/refs/incremental"
make -s iso-fixture iso-matrix iso-control STUDY="$study" SRC="$study/next/compiler" REV="$rev" \
  ORDERS='cursor shuffle1' TILES=49152 OUT="$study/refs/isolated-sanitizers" \
  CFLAGS='-O1 -gline-tables-only -fno-omit-frame-pointer -fsanitize=address,undefined -fno-sanitize-recover=all'
```

`isolated` also runs the second-revision [access sample](observation/access.h) and compares the ordinary job and edge traces to the first pin. `preparation` verifies all 66 choices against freshly built objects and the aggregate table. Run the negative controls with `iso-control` and `iso-fixture`. Check the [object hashes](observation/objects.sha256) and generated preparation table. The negative control checks its own diagnostic. Sanitizers cover the correctness harness and initialized tool paths. They cannot establish concurrent safety or detect leaks in children terminating via `_exit`.
