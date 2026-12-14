// dump_main.c: the scalar front's token kinds of a preprocessed file, a byte each, to stdout.
#define _GNU_SOURCE
#include "c_tape_scalar_front.c"
#include <stdio.h>
int main(int argc, char** argv)
{
    TapeArena arena;
    Tape tape;
    if (argc < 2 || !tape_arena_init(&arena, UINT64_C(12) << 30) || !tape_scalar_open(&tape, &arena, argv[1], 0, false)) { return 2; }
    if (tape.count == 0) { (void)tape_refill(&tape, 0); }
    fwrite(tape.kinds, 1, tape.count, stdout);
    for (uint32_t k = 0; k < TAPE_KIND_COUNT; k += 1) { fprintf(stderr, "%u %s\n", k, tape_kind_spellings[k] != NULL ? tape_kind_spellings[k] : "?"); }
    return 0;
}
