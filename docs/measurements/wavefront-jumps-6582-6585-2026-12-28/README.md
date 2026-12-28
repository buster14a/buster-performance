# Jump work and aggregate re-entry in Wavefront (#6582, #6585)

The parent is buster14a/buster at 1c4e6c05de1031a2c9f0b822fff075fa416a6d90.
Cloud runs on an EPYC 9V74 with the project's pinned Clang 23.1.4.
These are operation counts and static sizes. They measure no time.

## Inputs and parent

Build both static drivers with the vector flags from `./build.sh print-host-flags`
and `src/buster/app/drivers.flags`. Build a second pair with `parent-counts.patch`
applied. Run each input through both pairs, one source per fresh process.
All 70 instrumented objects equalled their production counterparts byte for
byte. Each production object linked with GCC and ran with exit code zero.
`parent.tsv` records object digests, the first immediate stack reservation of
`f`, the total count of `rep movsb` or relocations to `memcpy` in the
object and the eight source counters in the order of the patch's indices.

```sh
cc -O2 shape.c -o shape
./shape vla 512 > vla-512.c
./shape vla 512 65536 control > vla-512-ctrl.c
build/buster-cc -std=c17 -c vla-512.c -o a.o
build/buster-opt --wf-opt -O2 -std=c17 -c vla-512.c -o b.o
gcc a.o -o a && ./a
objdump -dr b.o
```

The columns of each input name give the generator's shape and size, then the
optional semicolon count (default 65,536). Pass `control` after that count
for `-ctrl`. Controls remove earlier labels on `long`, `forward` and `vla`,
and use a fixed bound on `exit` and `mixed`. The latter two have one VLA
and many direct jumps to one target, or as many VLAs as distinct targets,
respectively. `back` has a real jump behind the long suffix. The issue
reports describe the other shapes.

`parent-rad.txt` uses RAD Debugger 5b0d5f67a46af5fffa52322e95a116dabf393103,
the flags of `src/buster/tools/dev/corpora.h` with the Linux system header
layout of `wf_rad_layout`, and the same two production drivers. The counts
come from `objdump -dr`.
