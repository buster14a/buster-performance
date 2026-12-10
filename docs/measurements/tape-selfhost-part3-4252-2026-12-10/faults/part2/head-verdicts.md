# Part 2's planted faults at the head 402a7c6a5 (#4252, 2026-12-09)

Every fault of part 2's earlier lists, rerun at the head with `head-faults.py`: each alone, built (`./build.sh --jobs
3`, Develop) and `compiler test-tape` run in the checkout at 402a7c6a5; "caught" means test-tape failed. The lists ran
at the commits they were written for (wip, ow, ew, cv, cv2, el3, cpu4, cpu5, vec6, cpu5b, cpu5c: their .txt files);
the code moved after several of them, so this run takes every fault whose text the head still has (160, deduplicated:
`head-kept.json`, each tagged with its list and index) and the head's forms of the faults whose code was rewritten (17,
tagged `h:`). The base: the build exits 0 and test-tape exits 0 at 402a7c6a5 (`head-base-build.log`,
`head-base-tt.log`).

Faults with no head form, and why:

- wip-h:4 `memset: object taken`, wip-h:6 `memset: any type kind`: the binding's type test moved into
  tape_cc_library_compatible (a function type, no decoration): `post-faults.py`'s h:lib-kind and h:lib-decoration.
- cpu4:3-5 (`any strings`, `any class`, `const elements`): the builtin no longer tests the argument's class; the scan
  takes plain literals only (cpu5c:1, the section test, is the guard left: unreachable, cpu-vec-verdicts.md).
- cpu5:3 `scan: no string needed`: the term was dropped (an empty `()` is the argument count's refusal, cpu5c:0).
- ew:3-10 (the old extreme function's terms): replaced by tape_cc_builtin_elementwise, whose terms el3:7-15 and the
  h:ew-* faults cover.

## Run 1 (faults 0-46; stopped by the session's 30-minute background limit during fault 47, whose planted file was put
back from the head before run 2)

41 caught, 3 survived, 3 didn't build.

- 1 `wip-h:1 memset: any binding kind` (`binding->kind == TAPE_VALUE_GLOBAL` dropped): survived. Not equivalent until
  shown: under the fault, a binding of another kind reaches `cc->compiled->syms + binding->sym`, a symbol index that
  kind never set, and tape_cc_library_compatible. A local of another type, a pointer (decorated) and an enumerator (no
  function type) still leave; a typedef of memset's prototype named memset has an undecorated function type the row
  accepts. `post/add-typedef-cases.py` adds two refusal cases (a file-scope typedef; a block's typedef hiding the
  declaration); `post/post-faults.py` reruns the fault with them.
- 14 `wip-h:18 clrsb: sign shift one short` (sar by w-2): equivalent. x >> (w-2) differs from x >> (w-1) in bit 0 only,
  and only where bit w-2 of x differs from the sign; there t has bit w-2 set, so its highest bit (bsr's answer) is the
  same. Checked against __builtin_clrsbll on 10,000,010 values (edges and random): 0 differ.
- 15 `wip-h:19 clrsb: no or 1`: equivalent on the hardware. The or makes bsr's operand nonzero; without it, x = 0 or
  -1 gives a zero operand, and bsr with source and destination the same register leaves it 0 (AMD documents the
  destination unchanged; Intel calls it undefined), and 0 ^ (w-1) is the right answer. Elsewhere t << 1 has the same
  highest bit with or without bit 0. The or stays: it keeps the answer off an undefined case.
- 37-39 `wip-h:41-43` (the open scan's three calls): the build failed (-Werror: the replaced scan became an unused
  static function). Their forms that keep each scan used are `post-faults.py`'s h:open-*.

## Run 2 (faults 47-176, `head-faults-b.txt`)

- 60 `ew:17 driver: floating` (the driver's elementwise shape `.integer = true`): survived, unreachable from the tape.
  tape_cc_builtin_elementwise asks a row only where the elements are integers (`typed` tests
  BUSTER_TAPE_CLASSES_INTEGER), so its request's `floating` (`tape_class_in(cls, BUSTER_TAPE_CLASSES_FLOAT)`) is always
  false and `!operation->floating` always true. The term keeps the driver's shape right for a floating request, which
  the full pipeline's own rows refuse for max and min (llvm.maxnum).
