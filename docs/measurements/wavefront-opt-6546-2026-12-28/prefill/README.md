# Isolating demand-driven type construction

The [main comparison](../README.md) changes both who reads declarations and when optimizer types are built. This control fixes the first choice. All six executables use the frontend’s resolved declarations. They all walk the same identifier and field ranges. One data byte chooses whether to request types during the walk. All later uses go through the normal cache.

**Result.** Every arm produced the [same 1,594 objects and 1,594 O2 binary IR dumps](verified.txt) as the parent. Early construction of all eligible types added instructions on all eight inputs, even after counting cases where later code benefited from the filled cache. The cost is over 2% of the matched control on both small-file batches. A change that added a walk of the identifier table to the normal compiler would also have to pay for the walk itself.

| Corpus | Walk, no early construction | Walk with early construction | Extra instructions | Change |
| --- | ---: | ---: | ---: | ---: |
| c-testsuite | 65,814,471 | 67,548,447 | 1,733,976 | +2.63% |
| musl | 943,672,862 | 963,657,600 | 19,984,738 | +2.12% |
| Lua | 176,096,112 | 178,015,083 | 1,918,971 | +1.09% |
| SQLite | 382,411,008 | 383,057,009 | 646,001 | +0.17% |
| SQLite shell | 112,924,768 | 113,085,884 | 161,116 | +0.14% |
| RAD Debugger | 1,354,424,933 | 1,357,966,358 | 3,541,425 | +0.26% |
| radbin | 329,648,385 | 330,549,164 | 900,779 | +0.27% |
| lnk | 575,957,323 | 576,865,925 | 908,602 | +0.16% |

[All six counts](counts.tsv) use the same assembly-based estimate as [the main experiment](../METHOD.md#count-the-work). `sweep` is the control. The `functions`, `typedefs`, `objects` and `fields` columns fill only the selected kind. The last column fills all. These effects need not add up. Different names can share a type and earlier calls to the interner can change its later work. For example, constructing just fields early saved 16,836 instructions on the shell, about 0.015%, but added 1,347,911 on musl. The `release` column gives the ordinary candidate count for context. Its binary omits the experimental pass, so that column is outside the matched set.

[slots.tsv](slots.tsv) explains the relatively high cost of the pass on small files. The driver interns identifiers across a batch. The musl walk sees 748 slots for the first unit and 14,695 for the last. It examines 15,768,942 slots in total, of which 67,145 already have an eligible binding. Another 227,164 have a pending function prototype. There are also 4,018 physical fields. The shell has 7,786 identifier slots, 959 eligible bindings and 322 fields. SQLite has 15,796 slots, 3,209 eligible bindings and 531 fields.

## Design and limitations

[The added loop](prefill.inc) runs just before lowering the first stored body. A function whose parameter list is pending stays with the frontend. Even an empty pending list excludes it from this control. That accounts for the difference between `pending` here and the [nonempty pending lists](../reuse/lists.tsv). No record body is expanded just for this pass. Early construction requests each eligible binding in the final file environment and the physical fields already allocated. The binding journal remains in use, so an earlier definition can need a different version. This experiment isolates a policy within the prototype. It gives no timing for another implementation, and no lower bound on the cost of a different way of enumerating bindings.

The six counted drivers link the same object file, as do the six binary IR readers. [mask.c](mask.c) sets a data word. The tested values of `REQUEST` are 0, 1, 2, 4, 8 and 15. The extra value of 16 keeps the data word nonzero. [cmp-octal.txt](cmp-octal.txt) reports the request, byte position in decimal, and old and new byte values in octal. Only byte 5,976,577 changed in each driver. [The symbol address and section offsets](verified.txt) put this byte at `wf_experiment_mask` in `.data`. The [text section hashes](drivers.sha256) also match. The six readers differ at a single data byte too.

## Repeat

Take the [build settings](../METHOD.md#inputs-and-compilers) and the candidate in a disposable source tree. Include [prefill.inc](prefill.inc) immediately after the `s->name_max = 0u;` line with the comment “nothing is declared any more” in `src/buster/compiler/opt/capture.c`. With `P` set to an empty absolute directory, run

```bash
clang "${host[@]}" "${flags[@]}" -I"$R/prefill" -fno-pie -S src/buster/app/opt.c -o "$P/prefill.s"
"$W/blocks" < "$P/prefill.s" > "$P/counted.s"
clang -c "$P/counted.s" -o "$P/counted.o"
sed 's/cfg.opt_level = WF_OPT_O1;/cfg.opt_level = WF_OPT_O2;/' src/tests/compiler/opt/b1.c > "$P/reader.c"
clang "${host[@]}" "${flags[@]}" -I"$R/prefill" -Isrc/tests/compiler/opt -Wno-unused-function \
    -c "$P/reader.c" -o "$P/reader.o"
for k in 0 1 2 4 8 15
do
    d="$P/$k"
    mkdir "$d"
    clang -O2 -DREQUEST="$k" -fno-pie -c "$R/prefill/mask.c" -o "$d/mask.o"
    clang -fno-pie "$P/counted.o" "$d/mask.o" -o "$d/buster-opt" "${link[@]}"
    clang -O2 -DREQUEST="$k" -c "$R/prefill/mask.c" -o "$d/read-mask.o"
    clang "$P/reader.o" "$d/read-mask.o" -lm -o "$d/wf_opt_b1_test"
    QUIET=1 "$W/compare" "$I" "$d" "$d/batch" batch "${sys[@]}"
    "$W/compare" "$I" "$d" "$d/ir" ir "${sys[@]}"
    (cd "$d/batch" && sha256sum --quiet -c "$R/hashes/batched.sha256")
    (cd "$d/ir" && sha256sum --quiet -c "$R/hashes/b1-o2.sha256")
done
```

Read each `batch/*.log` as a single hexadecimal integer. Use `cmp -l` for binary differences and `llvm-objcopy --dump-section .text=code input scratch-copy` for the text bytes. To count the slots separately, replace the experimental include with [slots.inc](slots.inc) in a clean candidate tree. Build the ordinary compiler with a final host `-O1` and no assembly counter, leaving the target `-O2`. Run in batch mode, check all objects, and take each line that starts with `slots` in input order.
