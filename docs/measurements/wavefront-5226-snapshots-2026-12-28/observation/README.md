# Can shuffled fragments reproduce the serial object's bytes?

This page covers encoding and validation. The [later experiment](../ISOLATION.md) goes back to C tokens and also tests independent lowering.

**Yes, starting from recorded serial operations and effects.** At [buster e03e5b4b8](https://github.com/buster14a/buster/tree/e03e5b4b8ae2d7c0ab72d426a5515a7af3f5996f), the standalone experiment re-encoded 4,443 retained function fragments on one thread. All three complete `-O0` objects matched the unmodified `buster-cc`, including section contents, symbol and relocation order, padding and unwind information. This held in serial, reverse and four seeded shuffled encoding orders at each of three tile sizes. The independent checker checked all 4,589 functions in the three default objects, including eager ones.

**Scope** — The normal compiler still parsed declarations and lowered functions in its original order. This experiment observes it, freezes recorded declaration versions, detaches the resulting operations and effects, and tests downstream reordering. It relies on serial ownership for interned names, literal offsets, type IDs, section padding and new symbol requests. It exercises no parallel C lowering. The test tools do extra instrumented work and are unsuitable for speed measurements.

| Observed at tile 49,152 | RAD Debugger | radbin | lnk |
|---|---:|---:|---:|
| Complete object bytes | 7,559,896 | 1,050,976 | 1,618,528 |
| Functions checked independently | 2,409 | 564 | 1,616 |
| Stored definitions / roots / productive passes | 8,556 / 82 / 5 | 6,861 / 23 / 4 | 7,777 / 51 / 3 |
| Retained / check-only jobs | 2,293 / 8 | 558 / 8 | 1,592 / 4 |
| Retained body tokens / initial root tokens | 1,411,305 / 17,835 | 308,578 / 7,751 | 474,877 / 11,101 |
| Retained machine operations | 835,097 | 175,402 | 280,985 |
| Text bytes added | 4,025,861 | 827,872 | 1,266,534 |
| Ordinary / TLS text relocations added before final folding | 62,691 / 2,253 | 9,129 / 20 | 13,399 / 11 |
| New symbols / data relocations | 2,742 / 529 | 777 / 182 | 1,669 / 36 |
| Read-only / initialized / zero-fill bytes added | 95,417 / 17,536 / 33,107 | 27,262 / 9,233 / 32,800 | 31,796 / 2,208 / 33,004 |

The [object hashes](objects.sha256) include a negative control. The ordinary `buster-wf` matches production. Enabling `--census` changes all three objects, starting at byte 41 in the ELF header. Enabling `--record` on top of census produced the same changed bytes. The traced path changes [phrase reading](https://github.com/buster14a/buster/blob/e03e5b4b8ae2d7c0ab72d426a5515a7af3f5996f/src/buster/compiler/lower.c#L36692) and [always-inline behavior](https://github.com/buster14a/buster/blob/e03e5b4b8ae2d7c0ab72d426a5515a7af3f5996f/src/buster/compiler/lower_always_inline.c#L1078-L1089). The control does not apportion the difference between them. The stock [mop dumper](https://github.com/buster14a/buster/blob/e03e5b4b8ae2d7c0ab72d426a5515a7af3f5996f/src/tests/compiler/mops.c) explicitly declines all three because over-aligned locals cause a rewrite in encoded text.

## What has to be immutable

[observe.c](observe.c) uses Clang function-entry and exit hooks with trace mode disabled. It reads a single serial engine at the deferred walk, the function boundaries and encoder flushes. Its own nested calls have collection suppressed. It saves the object prefix and asserts that earlier data, literals and data relocations are unchanged at every boundary. It retains the mark at the first check-only transition. The serial compiler runs those checks. The publisher leaves their effects out.

| All deferred jobs including checks | RAD Debugger | radbin | lnk |
|---|---:|---:|---:|
| Struct and prototype lazy slices | 835 / 278 | 324 / 118 | 532 / 233 |
| Lazy parameter lists | 108 | 78 | 153 |
| Scope suspensions for structs / prototypes / always-inline | 670 / 278 / 72 | 286 / 118 / 61 | 460 / 233 / 113 |
| Ordinary / tag undo entries traversed on suspension | 18,639 / 423 | 11,019 / 375 | 12,749 / 236 |
| Local type swaps / member-cache puts | 99,658 / 9,917 | 41,641 / 2,157 | 57,297 / 3,991 |
| Binding changes / tag changes at job boundaries | 298 / 1 | 138 / 0 | 270 / 1 |
| New structs / fields / array entries | 242 / 5,262 / 172 | 102 / 1,700 / 66 | 125 / 2,837 / 105 |
| New signatures / overflow words / type rows | 171 / 269 / 43 | 90 / 85 / 13 | 141 / 204 / 15 |
| Updates to existing signature rows | 1,115 | 184 | 654 |

A suspension is a call, not the number of entries overwritten. Every observed suspension had a matching resume. [The inline reader](https://github.com/buster14a/buster/blob/e03e5b4b8ae2d7c0ab72d426a5515a7af3f5996f/src/buster/compiler/lower_always_inline.c#L505-L544) also suspends scopes. A plan covering only structs and prototypes misses it. [Local swaps](https://github.com/buster14a/buster/blob/e03e5b4b8ae2d7c0ab72d426a5515a7af3f5996f/src/buster/compiler/lower.c#L121-L131) include saves and restores and potentially writes of the old value. The type-extra table had zero net changes at job boundaries. Counting only its full setter or only pool growth misses temporary writes. No observed growth in identifier, string, integer, floating-point, vector, TLS data or TLS zero-fill counts establishes general immutability. TLS relocation lists grew on all three.

[updates.h](updates.h) compares the bytes of each retained update. The signature parameter words, extension offset, count and variadic bit were unchanged for 968 / 180 / 576 of them. Those differences are confined to [call-plan fields](https://github.com/buster14a/buster/blob/e03e5b4b8ae2d7c0ab72d426a5515a7af3f5996f/src/buster/compiler/lower.c#L11314-L11381). The remaining 147 / 4 / 78 also changed other fields. They need validation even with a per-worker ABI cache. For structures, 835 / 324 / 532 existing rows lost a lazy flag, 225 / 52 / 96 only gained the member-index flag, and 6 / 2 / 17 changed otherwise.

[snapshot.h](snapshot.h) seals thirteen tables after collecting serial boundary deltas. Lookup uses a handle and publication epoch, then applies the definition clock to completed declarations in reverse order. A later append is absent. A forward replay checks both sides of each change and every final row. At each encoding order [validation.h](validation.h) checks distinct lexical names against saved pre-job values for binding, tag, type extra and lazy prototype index. It checks 68,419 / 15,785 / 35,829 projections per order. The tables are immutable during reads. The full body reader still runs on the serial engine. Read projection can overcount shadowed names and miss dependencies introduced by lazy parsing.

The [clock fixture](fixture/clock.c) completes two arrays between three definitions. All six source-position readings matched the serial reader, including three where the file-end value differed. The resulting object matched and the linked test ran successfully. This follows the engine's current object-completion rules. Its [known language limitations](https://github.com/buster14a/buster/blob/e03e5b4b8ae2d7c0ab72d426a5515a7af3f5996f/docs/commands/wavefront-language.md#L44-L50) still apply to later prototypes and other histories.

| Earlier view used instead of the previous committed state | RAD Debugger | radbin | lnk |
|---|---:|---:|---:|
| 1 publication older, jobs with different projections | 24 | 19 | 34 |
| 7 older | 66 | 44 | 99 |
| 63 older | 118 | 68 | 173 |
| 255 older | 151 | 90 | 216 |
| File-end view for every job | 306 | 127 | 276 |

The recording layout costs 2,094,860 / 969,724 / 1,080,096 base bytes, 2,005,408 / 948,820 / 1,024,508 bytes of row heads and 372,488 / 110,040 / 220,546 bytes of version entries. The counts omit allocation slack, epoch indices, mirrors, trace storage and the compiler engines. They describe a test oracle. A production path would need sparse indices or shared immutable pages, with its overhead measured separately.

## Discovery and publication

[graph.h](graph.h) decodes packed bodies with `tok_off` in bytes and `data_off` in words. It verifies the identifier sequence against every actual body tile. The three stores were entirely packed. A separate transitive scan starts from initial roots. It predicts eligibility by name without using serial publication order. The following counts are offline coverage. The experiment inventories all definitions before running the closure and provides no evidence for a 150 µs scan.

| Name-hint experiment | RAD Debugger | radbin | lnk |
|---|---:|---:|---:|
| Retained jobs missed by a name followed by `(` only | 777 | 389 | 503 |
| Retained jobs missed by every matching identifier | 0 | 0 | 0 |
| Extra bodies suggested / of which check-only | 60 / 8 | 50 / 8 | 60 / 4 |
| Tokens in extra bodies | 1,225 | 1,032 | 1,130 |
| Identifiers inspected in reached bodies | 393,546 | 81,865 | 129,761 |
| Ready bitmap bytes, rounded to 64-bit words | 1,072 | 864 | 976 |

Adding the lazy list to each body scan did not change coverage. These inputs can refute the generality of a 1 KiB bitmap and a calls-only predictor. They cannot establish that the wider scan always finds every job. Only the publisher's committed eligibility matters.

The publisher starts from named undefined functions and eligible C99 definitions. It picks the highest ready definition below its cursor, wrapping only when necessary. It incorporates new symbol IDs after committing each result. It checks every selection against the recorded sequence. All 82 / 23 / 51 initial roots and 2,211 / 535 / 1,541 subsequent first discoveries were reproduced. Every first discovery was represented by some relocation on these inputs. In lnk, definition 7370 first names 7369 through data alone. The three edge tables contain 10,700 / 1,422 / 5,320 unique connections. They include later references, cycles and references to roots.

[encode.h](encode.h) reuses the unchanged encoder in distinct scratch storage. It records only the operations surviving dead-code rewind. It isolates label offsets, patches, ordinary and TLS relocations, recreates the frame-size fixup after a prologue was flushed and derives the realignment jumps from local labels. [handles.h](handles.h) turns operands into local handles identifying a recorded owner and offset. [publish.h](publish.h) places the detached data, zero-fill, requests and text in serial order, resolves handles, verifies pre-ELF contents and calls the existing ELF writer for the local fold and final layout. Each result is checked against the first reconstructed ELF. That ELF is checked against the observer's ordinary serial output and compared on disk against production. The observer copies the eager text prefix only.

| Fragment costs for the retained phase | RAD Debugger | radbin | lnk |
|---|---:|---:|---:|
| Already-encoded frame size fixes / realignment stubs | 13 / 9 | 5 / 8 | 2 / 10 |
| Serial / private nonempty flushes | 150 / 2,333 | 38 / 566 | 58 / 1,596 |
| Serial / private unused 16-lane positions | 1,111 / 16,759 | 310 / 4,198 | 423 / 11,511 |
| Handles / references to another deferred owner | 68,116 / 19,123 | 10,090 / 3,741 | 15,081 / 6,258 |
| Total detached bytes / largest fragment | 6,047,646 / 867,538 | 1,147,175 / 116,559 | 1,723,350 / 116,907 |
| Largest fragment plus its declaration log | 893,574 | 127,847 | 134,411 |
| Fragments above 256 KiB before the log | 3 | 0 | 0 |

Detached bytes include text, initialized data, literals, 16 bytes per new symbol or relocation and 12 bytes per handle. They exclude BSS contents, scratch, capacities, header structs, declaration logs, transient maps and input spans. Real arena traffic depends on packing and placement. The largest RAD Debugger fragment alone has 514,573 bytes of code. The current encoder's 8,192-entry ring alone takes 64 KiB before padding. A 20 KiB total private budget would require a different design. The 256 KiB pre-touched worker control in #5864 concerns scratch. Keep the output arena separate. Unused lane counts describe the last partial group of each flush and cannot be converted into elapsed time.

Tile sizes 4,096, 24,576 and 49,152 matched on all 24 non-log job columns and every edge. The log-size column changed on 27 / 5 / 8 jobs at 4,096 and 11 / 1 / 7 at 24,576 relative to 49,152. Cache and bookkeeping state can differ while output stays identical.

### Boundaries

This deliberately bounded experiment now exercises function aliases and forced roots in the [publication fixture](fixture/publication.c). It rejects extra sections, ifunc and nonfunction aliases, label-address data fixups, initialized TLS contributions, recorded null checks, pragma-weak processing and outstanding prefix patches. The serial compiler handles check-only diagnostics. This encoding-only replay carries forward recorded alignment and symbol metadata and consults frozen source names. It cannot prove the one-thread ≤1% gate, end-to-end equivalence across all corpora, race freedom, or the cost of lazy parsing and validation.

## Reproduce the object study

From this directory use the setup below. GNU make, Bash, GCC, glibc development files, binutils, Git and an x86-64 CPU supporting the listed vector features are required. The observer works only with assertions. For another host use an absolute path for `STUDY` and set up scratch checkouts first.

```sh
study=/absolute/path/to/empty/study
mkdir -p "$study/refs"
git clone https://github.com/buster14a/buster.git "$study/compiler"
git -C "$study/compiler" checkout --detach e03e5b4b8ae2d7c0ab72d426a5515a7af3f5996f
(
    cd "$study/compiler"
    export XDG_CACHE_HOME="$study/refs/cache"
    BUSTER_HOST_ARCH=vector ./build.sh print-host-flags > "$study/refs/host-flags"
    gcc -std=c17 -O2 src/buster/tools/ci/fetch-pinned.c -o "$study/refs/fetch-pinned"
    "$study/refs/fetch-pinned" raddebugger "$study/refs/raddebugger"
)
make headers STUDY="$study"
make -s verify tiles STUDY="$study"
make -s verify tiles STUDY="$study" OUT="$study/refs/sanitized" \
  CFLAGS='-O1 -gline-tables-only -fno-omit-frame-pointer -fsanitize=address,undefined -fno-sanitize-recover=all'
```

The [Makefile](Makefile) uses [RAD Debugger 5b0d5f67](https://github.com/EpicGamesExt/raddebugger/tree/5b0d5f67a46af5fffa52322e95a116dabf393103), clang 23.1.4 `7a941dfb`, project host flags and `drivers.flags`, fixed `__TIME__` and `__DATE__` and a common include order. The [13 package hashes](debs.sha256) were checked against the signed Debian 13.8 trixie amd64 package index of 21 November. The target extracts only headers locally. On a later mirror the named archives may require the Debian snapshot archive. For reproducibility use Debian 13 headers, glibc development files `2.41-12+deb13u4` and linux-libc-dev `6.12.107-1`.

The generated `dependencies.sha256` covers the union of clang `-M` output for the three top-level sources. The paths are relative to the RAD build directory, absolute under `/usr/include`, or normalized to `CLANG/` and `GUI/`. This lists 454 RAD inputs, 139 clang headers, 39 extracted headers and 223 system headers. The list is a reproducibility check, not an assertion that independent preprocessors consult identical files. On a changed toolchain or header set, `make check tiles` performs same-host comparisons and `make verify` also requires these exact hashes and trace contents.

[metrics.h](metrics.h) emits the job and edge formats, one pair per input under `OUT`. Job indices and definition IDs start at 1. Parent zero denotes a root. `last_revision` is the last boundary with a changed lexical name projection before the job. `stale_mask` uses bits 0 through 4 for the five earlier views above. Edge cause bits 1, 2 and 4 indicate text or TLS, data and first naming respectively. The [online analysis](../ONLINE.md) separates these untimed observations from the historical measurements.
