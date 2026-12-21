# How an unsigned byte became 273

A Linux x86-64 example at the boundary between two C compilers. It is the public reproducer for
[buster#5669](https://github.com/buster14a/buster/issues/5669), and a fresh case in the family of
[buster#5556](https://github.com/buster14a/buster/issues/5556).

```c
// callee.c
unsigned char project(unsigned int x) { return x + 17u; }

// caller.c
unsigned char project(unsigned int x);
int observed(void) { return project(256u); }
```

256 plus 17 is 273, or `0x111`. Converted to `unsigned char` it is `0x11`, and widened back to `int` it must be
**17**. The files are compiled separately, without LTO, and each side is built by either Buster's compiler
(wavefront) or a reference compiler at `-O2`.

| Caller | Callee | Base [`61e5062`](https://github.com/buster14a/buster/commit/61e506226c9f9ed45731b55ba0afdafba142a0e8) | [PR #5617](https://github.com/buster14a/buster/pull/5617) at [`6a1c125`](https://github.com/buster14a/buster/commit/6a1c1258697ae6a8993272184c651f848f34c5ed) | `main` at [`611c174`](https://github.com/buster14a/buster/commit/611c174) |
|---|---|---:|---:|---:|
| Reference | Reference | 17 | 17 | 17 |
| Reference | Wavefront | 17 | 17 | 17 |
| Wavefront | Reference | 273 | 273 | **273** |
| Wavefront | Wavefront | 273 | 17 | 17 |

[`results.txt`](results.txt) has the output. The first two columns come from the review kit David supplied
(Clang 22.1.8 and GCC 14.2, three repeats each, 20 December 2026); the `main` column was run for this record
(clang 23.1.8 and gcc 13.3, three repeats each, identical). Later revisions may fix it.

## What happened

The reference callee is `lea 0x11(%rdi),%eax; ret`: the low byte holds 17 and the rest of the register is not
part of a byte result. Clang and GCC callers extend from the low byte. The wavefront caller uses the whole
register, so it reads 273.

#5556 reported the bug with wavefront on both sides and proposed converting in the callee, after which "the
caller may then keep reading `eax` whole". PR #5617 did that, and its tests passed: they call wavefront-built
functions from wavefront and from clang, never another compiler's function from wavefront. Swapping the callee's
object file for another compiler's shows the obligation that stayed with the caller.

## Run it

On a Linux x86-64 host with AVX-512 (see `src/buster/compiler/host_isa.h` for the exact set), clang and
optionally gcc, from a Buster checkout at the revision to test:

```sh
mkdir -p build
clang -O3 -march=native -fno-strict-aliasing -Wall -Wextra -Werror -static \
  -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start \
  -Isrc tools/wavefront/wf_cc.c -o build/buster-wf-cc
HOST_CC=clang sh /path/to/this/record/run.sh "$PWD/build/buster-wf-cc"
HOST_CC=gcc sh /path/to/this/record/run.sh "$PWD/build/buster-wf-cc"
```

[`run.sh`](run.sh) builds the reporter and links with the reference compiler, prints one line per pairing and
exits 0 only if all four print 17. This is a targeted correctness check; it measures neither overall accuracy
nor performance.
