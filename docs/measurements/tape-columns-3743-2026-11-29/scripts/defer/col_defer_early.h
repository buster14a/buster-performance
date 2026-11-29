// col_defer_early.h: the defer emulation's state, for the hooks in the generator's jump helpers and the object's
// relocation functions (see col_defer.c).
#ifndef COL_DEFER_EARLY_H
#define COL_DEFER_EARLY_H
#include <stdint.h>
#include <stdio.h>

typedef struct ColDeferred ColDeferred;
struct ColDeferred
{
    uint32_t pos;          // the statement's first token (an if head's `if`)
    uint32_t hole;         // the code's offset where its code belongs
    int32_t locals;        // the frame's depth there
    uint32_t function;     // its function's index among the batch's
    uint32_t names;        // its first name's index in the snapshot
    uint32_t label;        // an if head: where its false jumps go, known at the if's end
    uint32_t label_holes;  // and the holes before that place
    uint32_t pad;
};

typedef struct ColPlaced ColPlaced;
struct ColPlaced
{
    uint32_t fragment;     // the second pass: where the statement's code is in the fragments' span,
    uint32_t length;       // and how long
};
_Static_assert(sizeof(ColDeferred) == 32u, "a set-aside statement's record is 32 bytes");

typedef struct ColJump ColJump;
struct ColJump
{
    uint32_t field;        // the displacement's offset in the code
    uint32_t holes;        // the holes before it (an emission record) or before its target (a patch record)
};

typedef struct ColFunction ColFunction;
struct ColFunction
{
    uint32_t sym;
    uint32_t start;
    uint32_t end;
    uint32_t holes_start;  // the batch's holes before its first byte
    uint32_t frame_patch;
    int32_t frame_max;
    uint32_t out_args_max;
    int32_t va_save;
    uint32_t va_gp;
    uint32_t va_fp;
    uint32_t va_stack;
    int32_t return_slot;
    uint32_t function_type;
    uint32_t pad[3];
};

typedef struct ColDefer ColDefer;
struct ColDefer
{
    uint32_t mode;             // 0: off; 1: statements are set aside
    uint32_t batch;            // a function's end flushes where this many wait
    uint32_t sorted;           // the second pass in the keys' order (0: in source order)
    uint32_t ifs;              // if heads are set aside too
    uint32_t second;           // 0: the flush compiles nothing (the first pass alone)
    uint32_t prefetch;         // the second pass asks for the tokens of the statement this many ahead (0: no)
    uint32_t key_tokens;       // the key's tokens, 8 at most
    uint32_t order;            // which sort (col_defer_sort_wide)
    uint32_t shadow_bias;      // the token shadow[0] stands for: the batch's first
    uint32_t count;            // statements waiting
    uint32_t tag;              // what a relocation is filed under: the holes so far; a fragment's record in the second pass
    uint32_t snapshot_used;
    uint32_t jump_count;
    uint32_t patch_count;
    uint32_t function_count;   // the batch's functions that have ended
    uint32_t function_holes;   // the holes before the current function's first byte
    uint32_t relocs_first;     // .text's relocations and the fixups before the batch
    uint32_t fixups_first;
    uint32_t text_first;       // the code's offset where the batch starts
    uint32_t linked_used;
    uint64_t* keys;
    uint64_t* keys_other;
    ColDeferred* records;
    ColPlaced* placed;
    uint32_t* cum;
    uint32_t* delta;
    void* snapshot;            // TapeValue: the names' bindings as they were at each set-aside statement
    uint32_t* shadow;          // by token: a name's index in the snapshot
    uint8_t* fragments;        // the second pass's code
    uint8_t* linked;           // the link's output
    ColJump* jumps;
    ColJump* patches;
    ColFunction* functions;
    uint16_t* reloc_tags;      // by relocation of .text
    uint16_t* fixup_tags;
    uint32_t* scratch;         // the moved offsets
    FILE* dump;                // a line a fragment: its first token, its length
    // counts of a compile
    uint64_t statements;
    uint64_t if_heads;
    uint64_t tokens;           // (counted under COL_DEFER_STATS)
    uint64_t names;
    uint64_t refused;
    uint64_t refused_ifs;
    uint64_t flushes;
    uint64_t fragment_bytes;
    uint64_t jumps_linked;
    uint64_t relocs_linked;
    uint64_t cycles_sort;
    uint64_t cycles_second;
    uint64_t cycles_link;
    uint8_t classes[128] __attribute__((aligned(64)));
};
static ColDefer col_defer;

#define COL_DEFER_JUMP(field_) do { if (col_defer.mode != 0) { col_defer.jumps[col_defer.jump_count] = (ColJump){ .field = (field_), .holes = col_defer.count }; col_defer.jump_count += 1; } } while (0)
#define COL_DEFER_PATCH(field_) do { if (col_defer.mode != 0) { col_defer.patches[col_defer.patch_count] = (ColJump){ .field = (field_), .holes = col_defer.count }; col_defer.patch_count += 1; } } while (0)
#define COL_DEFER_BACK(field_) do { COL_DEFER_JUMP(field_); COL_DEFER_PATCH(field_); } while (0)
#define COL_DEFER_RELOC(section_, index_) do { if (col_defer.mode != 0 && (section_) == TAPE_SECTION_TEXT) { col_defer.reloc_tags[index_] = (uint16_t)col_defer.tag; } } while (0)
#define COL_DEFER_FIXUP(index_) do { if (col_defer.mode != 0) { col_defer.fixup_tags[index_] = (uint16_t)col_defer.tag; } } while (0)
#define COL_DEFER_LABEL(record_, here_) do { if ((record_) != 0) { col_defer.records[(record_) - 1u].label = (here_); col_defer.records[(record_) - 1u].label_holes = col_defer.count; } } while (0)
#endif
