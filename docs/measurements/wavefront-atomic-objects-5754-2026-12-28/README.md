# Atomic accesses for `_Atomic` pointers, structs and 16-byte types: compile time and checks

28 December 2026 · Ryzen 7 9700X · [PR #6649](https://github.com/buster14a/buster/pull/6649) · [issue #5754](https://github.com/buster14a/buster/issues/5754)

**Both drivers are within the 1% gate.** `buster-cc` is level with main; `buster-opt -O2` is 0.3% to 0.5% slower. None of the
corpora has such an object, so this is what the tests for one and the changed layout cost.

| Driver | Corpus | Mean of eight placements | Slowest placement | Main against itself |
| --- | --- | ---: | ---: | ---: |
| `buster-cc` | sqlite3 | 0.9998 | 1.0018 | 1.0000 |
| `buster-cc` | shell | 0.9992 | 1.0017 | 1.0024 |
| `buster-cc` | lua33 | 1.0015 | 1.0083 | 1.0006 |
| `buster-cc` | musl1336 | 0.9996 | 1.0039 | 0.9999 |
| `buster-cc` | ctest220 | 0.9989 | 1.0013 | 1.0053 |
| `buster-opt -O2` | sqlite3 | 1.0027 | 1.0095 | 1.0004 |
| `buster-opt -O2` | shell | 1.0036 | 1.0082 | 0.9996 |
| `buster-opt -O2` | lua33 | 1.0045 | 1.0081 | 0.9985 |

Head `2ad5bc8926e4eb06997f7785aa2845e140ff4cb5`, base `ac967993e772210cea5c2f0fc4c818059bcd6e27`. `c620740e6` behind that head changes
only fixtures. `sweep/cc` and `sweep/opt` have each sweep's manifest with the hashes of the drivers and the inputs, its raw
samples, its log and `report.txt`, what `wf_bench --sweep report` said.

```sh
BUSTER_SWEEP_BASE=ac967993e772210cea5c2f0fc4c818059bcd6e27 BUSTER_SWEEP_CORPORA=sqlite3,shell,lua33,musl1336,ctest220 \
    build/wf_bench --sweep build DIR INPUTS 2ad5bc8926e4eb06997f7785aa2845e140ff4cb5
BUSTER_SWEEP_DRIVER=buster-opt BUSTER_SWEEP_BASE=ac967993e772210cea5c2f0fc4c818059bcd6e27 BUSTER_SWEEP_CORPORA=sqlite3,shell,lua33 \
    build/wf_bench --sweep build DIR INPUTS 2ad5bc8926e4eb06997f7785aa2845e140ff4cb5
```

`sweep/cc-cleared` is `buster-cc` again, for the head that the review cleared, `d0c1e565cb5203f20b0048548a1811cf12def89f`, over
its merge base `3865fa0287eab816319ff75e690504184e3a9c2e`. Within the gate: sqlite3 0.9986, shell 1.0006 and lua33 1.0027 on
average, slowest placement 1.0075.

`sweep/opt-cleared` is `buster-opt -O2` for the same head and base. Within the gate: sqlite3 1.0027, shell 1.0028 and lua33 1.0024
on average, slowest placement 1.0077.

## Checks that aren't in the gates

- **`checks/clobber.s`, `clobber_count.c`:** a wrapper for each of libatomic's functions that the compiler calls. It writes garbage to
  `xmm0`-`xmm8`, `xmm15`, `r10` and `r11` and counts calls with a misaligned stack. Linked with `-Wl,--wrap=__atomic_load` and
  so on, `values/atomic_objects.c` prints the same from clang, `buster-cc` and `buster-opt -O1` and `-O2`, with about 160,000
  calls a run and none misaligned.
- **`checks/combined_6522.c`, `combined_6522_main.c`:** narrow atomic updates with `__int128` operands
  ([PR #6522](https://github.com/buster14a/buster/pull/6522)) between steps of atomic pointers. On a merge of `2f189613` with
  the head of that time, both drivers print what gcc's code does: `205 205 192 48 -142 261 1 3.75 | 17 117 10 10 128 158 | 7 11 11 48` and
  `80000 0 240000 0 10000`. clang refuses `p += n`.
- **`checks/combined_6656.c`:** atomic vectors and structs beside vector members, on a merge of `c620740e6` with
  [PR #6656](https://github.com/buster14a/buster/pull/6656) (`6970ebb6`) and [PR #6658](https://github.com/buster14a/buster/pull/6658)
  (`485843ee`). It agrees with clang only if `wf_check_record_value_cold` compares the plain type, `wf_ty_unatomic(eng, ty)`.

## Where clang 23.1.8 is no reference

It refuses `p += n` for an atomic pointer. It updates an atomic complex number by a load and a store. It converts the 1.5 of
`i += 1.5` to `__int128` before it adds. `x += 1` on an atomic `long double` doesn't end if the object's padding isn't 0. And
`*q = object = *r` and `return object = x` write 4 bytes to a struct of 3, which AddressSanitizer reports in clang's own code.
