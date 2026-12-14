#!/bin/bash
# emitv.sh BASE: the tape harness of src-BASE with the generator's emitters out of line, one build a choice: rr (the
# register form), rb (register and base), rm (register and operand), all three. Run under the lock.
W=$(cd "$(dirname "$0")" && pwd); cd "$W"
base=$1
variant() {
  tag=$1; shift
  rm -rf src-$base-$tag; cp -r src-$base src-$base-$tag
  for f in "$@"; do sed -i "s|^static inline void $f(|static __attribute__((noinline)) void $f(|" src-$base-$tag/buster/compiler/c_tape_x86.c; done
  grep -c "^static __attribute__((noinline)) void tape_x_r[rbm](" src-$base-$tag/buster/compiler/c_tape_x86.c
  ./mk.sh $base-$tag | awk '{ print $5, $9 }'
}
variant rr tape_x_rr
variant rb tape_x_rb
variant rm tape_x_rm
variant all tape_x_rr tape_x_rb tape_x_rm
