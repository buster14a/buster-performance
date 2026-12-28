# Qualification of the binaries in the timing manifests

The source review [cleared 214e4f725e7b](https://github.com/buster14a/buster/pull/6688#issuecomment-8159667021)
after the Cloud and minipc correctness comparisons in [verified/updated](../../verified/updated).
The merge base is 0800396d67240272638ae0c0e5b7d95c96e309ba. Each row
in checks.tsv identifies a program in the matching manifest. Before submitting
each sweep I checked its sixteen binaries on Cloud, after the build
verified placements, using exactly the paths and hashes in that manifest.
No timing is inferred from these checks.

To reproduce from the buster work tree, use the toolchain specified by
each side of the change, Clang 23.1.4. Fetch the pinned wavefront inputs.
Build the tool from the reviewed checkout. For each of buster-cc and
buster-opt set BUSTER_SWEEP_DRIVER, set BUSTER_SWEEP_CORPORA to
`sqlite3,shell,lua33,musl1336,ctest220,raddbg,radbin,lnk` and run

```sh
clang -std=gnu17 -fno-strict-aliasing -Isrc -O2 src/buster/tools/dev/bench.c -o build/wf_bench -lm
build/wf_bench --sweep build "$dir" "$inputs" 214e4f725e7b9532b7b05caefb4d1026b072fa18
```

The check uses base and head at pads 0, 528, 1056, 1584, 2112, 2640,
3168 and 3696. For each, the program is `$dir/$arm/p$pad/buster-cc`, even
for the optimizing driver. Give the latter --wf-opt -O2.

* Compile the five inputs from ../../shape.c named below with -std=c17 -c.
  Compare each object byte for byte with that arm's validated object,
  link with GCC and run it. The digest column objects_sha256 is computed
  in an individual working directory as follows.

```sh
sha256sum vla-512.o exit-4096.o forward-1024.o long-128.o back-1-65537.o | sha256sum
```

* Compile the eight negative cases in ../../verified/focused at the relative paths
  `focused/neg_*.c` with -std=gnu17 -w -c. Require status 1, no object,
  and compare the entire diagnostic stream. Collect one file named
  neg_NAME.err per source, then `LC_ALL=C sha256sum neg_*.err | sha256sum`
  in C name order. This gives refusals_sha256.
* Compile ../../verified/review/review-select.c, adding --opt-verify and
  --opt-report on the optimizing driver, and check its full report.
  select_sha256 is the object hash. Link to the Clang -O0 caller from
  that directory, require exit 0 under a 256 KiB stack and compare the
  full output against clang-0.txt.
* Compile expr.c and tail.c from ../../verified/lifetimes and con.c
  and lit.c from ../../verified/updated/work with -std=gnu17 -w.
  Use the same optimization options including verification as for
  review-select.c. Check each arm's object and report against its
  production control, link with GCC and run under a 1 MiB stack.
  The parent opt build of expr.c needs 2 MiB. Parent cc returns 1
  for tail.c. The corrected builds must all exit 0 at 1 MiB.
  Compute lifetimes_sha256 as follows.

```sh
sha256sum expr.o tail.o con.o lit.o | sha256sum
```

All placements within each arm must give the same four hashes. The
long-128 objects differ across arms as expected. The controls in
../../verified/updated give the separate reasons for differences
in the lifetime tests. The program
hashes are the ones the 9700X verifies before taking samples.
