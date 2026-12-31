# Does it pay to defer only declarations from includes?

For the [shell review](https://github.com/buster14a/buster/pull/6786#issuecomment-8173420132) I tested an include-only policy directly. The two SQLite inputs each mix a large main file with headers. In the shell **528 of 638** main-file bindings were used and **238 of 1,500** included bindings were used. SQLite requested **2,486 of 2,926** in the main file and **36 of 2,231** in includes. Even for the main files the optimizer often needs just a result type. Fully constructing those names early cost more instructions overall on both units.

## Count names at the end of capture

The [diagnostic build](origin.h) labels expanded tokens by include depth. It remembers the origin of the last file-scope assignment to each binding, including declarations accepted by the phrase reader. It counts a name once even if the frontend saw many declarations. `both` in [units.tsv](units.tsv) marks the three shell names written on both sides of the boundary. All three last appeared in the main file. This count is about the declaration site. It does not identify the source of text in a macro definition.

| File | Last binding | Names | Full type | Only result | Neither | Pending list read |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| Shell | Main, resolved | 635 | 201 | 324 | 110 | — |
| Shell | Main, list pending | 3 | 1 | 2 | 0 | 3 |
| Shell | Include, resolved | 320 | 37 | 0 | 283 | — |
| Shell | Include, list pending | 1,180 | 16 | 185 | 979 | 201 |
| SQLite | Main, resolved | 2,891 | 489 | 1,996 | 406 | — |
| SQLite | Main, list pending | 35 | 0 | 1 | 34 | 1 |
| SQLite | Include, resolved | 314 | 10 | 0 | 304 | — |
| SQLite | Include, list pending | 1,917 | 1 | 25 | 1,891 | 26 |

Four predefined names on each input have no source declaration. They are `__builtin_va_list`, `__int128_t`, `__uint128_t` and `__auto_type`. One receives a full request in SQLite. Adding them reconciles these counts to the separate [binding census](../reuse/README.md). Pending means the frontend still has a prototype number recorded for the name. Read counts subsequent frontend list materializations. The optimizer never saves a file declaration to parse later.

## Hold the code fixed and vary the policy

The [insertion](start.inc) walks the same bindings in the same order in each test build. A one-byte change to a data word selects which groups to construct on this walk. Mask zero leaves all names for their first use. The numbers below are **extra estimated instructions relative to mask zero** in the same pass. They include any resulting savings at later uses. Ranges cover five runs with alternating mask order. All [90 objects](repeats.tsv) and all [18 O2 binary IR dumps](counts.tsv) matched the parent. Each group of nine drivers and nine readers has a common code section. See the [hashes](drivers.sha256) and [byte offsets and octal values](differences.txt).

| Mask | Requested before first use | Shell, mean (range) | SQLite, mean (range) |
| ---: | --- | ---: | ---: |
| 1 | Resolved main | +105,858 (105,852 to 105,866) | +572,929 (572,926 to 572,940) |
| 2 | Resolved includes | +70,003 (69,992 to 70,006) | +72,801 (72,798 to 72,812) |
| 3 | All resolved | +175,296 (175,288 to 175,302) | +652,094 (652,086 to 652,114) |
| 4 | Pending main | −557 (-557 to -557) | +59,777 (59,777 to 59,777) |
| 5 | All main | +106,419 (106,411 to 106,425) | +632,801 (632,790 to 632,818) |
| 8 | Pending includes | +1,408,506 (1,408,498 to 1,408,512) | +2,543,491 (2,543,477 to 2,543,505) |
| 10 | All includes | +1,476,958 (1,476,924 to 1,476,966) | +2,614,690 (2,614,631 to 2,614,883) |
| 15 | All four groups | +1,582,632 (1,582,587 to 1,582,643) | +3,243,168 (3,243,118 to 3,243,356) |

Mask 5 most closely implements the review proposal for this design. Only included declarations stay on demand. Mask 1 does so while leaving the frontend’s outstanding lists alone. Both cost extra work on both inputs. Mask 4 saves a few hundred instructions on the three pending main-file names in the shell. All three were needed anyway. On SQLite, opening the corresponding 35 lists costs much more than it saves. No origin markers or policy switches are in the submitted code. This is a test of the cost of projecting resolved bindings and requesting lists. The source branch in the review had a different parser and storage model.

## How to repeat

Use the [common build setup](../METHOD.md#inputs-and-compilers). In a disposable copy of the candidate apply [instrument.patch](instrument.patch). The test is deliberately restricted to one input per process and these two corpora. It stops if it encounters unsupported replay or spill paths or if a pending expansion crosses origins. Use the same instrumented sources for the report and the counted drivers.

```bash
git apply "$R/origin/instrument.patch"
extra=(-I"$R/origin" -include origin.h)
clang -DREQUEST=0 -O2 -fno-pie -c "$R/prefill/mask.c" -o report-mask.o
clang "${host[@]}" "${flags[@]}" "${extra[@]}" -DORIGIN_REPORT -O0 -fno-pie \
    src/buster/app/opt.c report-mask.o -o buster-opt "${link[@]}"
clang "${host[@]}" "${flags[@]}" "${extra[@]}" -fno-pie -S src/buster/app/opt.c -o origin.s
"$W/blocks" < origin.s > counted.s
clang -c counted.s -o counted.o
sed 's/cfg.opt_level = WF_OPT_O1;/cfg.opt_level = WF_OPT_O2;/' src/tests/compiler/opt/b1.c > reader.c
clang "${host[@]}" "${flags[@]}" "${extra[@]}" -Isrc/tests/compiler/opt \
    -Wno-unused-function -c reader.c -o reader.o
for k in 0 1 2 3 4 5 8 10 15
do
    mkdir "$k"
    clang -O2 -fno-pie -c -DREQUEST="$k" "$R/prefill/mask.c" -o "$k/mask.o"
    clang -O2 -c -DREQUEST="$k" "$R/prefill/mask.c" -o "$k/read-mask.o"
    clang -fno-pie counted.o "$k/mask.o" -o "$k/buster-opt" "${link[@]}"
    clang reader.o "$k/read-mask.o" -lm -o "$k/wf_opt_b1_test"
done
```

Run `compare` on the report driver in `obj` mode with `CORPUS=shell` and `CORPUS=sqlite3`. Keep the lines starting with `origin ` from each object log. Then repeat the following for each corpus and policy using a fresh output directory for each pass.

```bash
QUIET=1 CORPUS="$corpus" "$W/compare" "$I" "$PWD/$k" "$out" all "${sys[@]}"
```

Read the hexadecimal instruction count from `$out/$corpus-0000.o.log`. Compare the object and IR hashes to [objects.sha256](../hashes/objects.sha256) and [b1-o2.sha256](../hashes/b1-o2.sha256). For passes two through five request `obj` only. Check executable differences with `cmp -l` against mask zero and use `llvm-objcopy --dump-section .text=code` to compare the code sections. File paths, object ordering and toolchain versions can affect the exact counts.
