// Single-threaded x86-64 ET_EXEC. Count every original PC, including a PC
// reached in several differently split DynamoRIO basic blocks.
#include "dr_api.h"

#define BUSTER_FIRST 0x400000u
#define BUSTER_LIMIT 0xb00000u
#define BUSTER_BLOCKS 200000u
#define BUSTER_INSNS 2000000u

typedef struct
{
    uint64 hits;
    unsigned start;
    unsigned end;
} Block;

static Block blocks[BUSTER_BLOCKS];
static unsigned addresses[BUSTER_INSNS];
static unsigned nblocks;
static unsigned naddresses;
static uint64 counts[BUSTER_LIMIT - BUSTER_FIRST];
static file_t out;
static ptr_uint_t strlen_pc;
static uint64 static_calls[0x140000];

static void observe(ptr_uint_t address)
{
    if (address >= BUSTER_FIRST && address < BUSTER_FIRST + 0x140000)
    {
        ++static_calls[address - BUSTER_FIRST];
    }
}

static void hit(Block *block)
{
    block->hits++;
}

static dr_emit_flags_t analyse(void *ctx, void *tag, instrlist_t *bb, bool trace, bool translating)
{
    if (!translating)
    {
        if (trace || nblocks == BUSTER_BLOCKS)
        {
            dr_abort();
        }
        Block *block = &blocks[nblocks++];
        block->start = naddresses;
        for (instr_t *in = instrlist_first_app(bb); in; in = instr_get_next_app(in))
        {
            ptr_uint_t pc = (ptr_uint_t)instr_get_app_pc(in);
            if (pc < BUSTER_FIRST || pc >= BUSTER_LIMIT || naddresses == BUSTER_INSNS)
            {
                dr_fprintf(STDERR, "unexpected pc %p\n", (void*)pc);
                dr_abort();
            }
            addresses[naddresses++] = pc - BUSTER_FIRST;
        }
        block->end = naddresses;
        dr_insert_clean_call(ctx, bb, instrlist_first_app(bb), (void *)hit, false, 1, OPND_CREATE_INTPTR(block));
        if ((ptr_uint_t)tag == strlen_pc)
        {
            dr_insert_clean_call(ctx, bb, instrlist_first_app(bb), (void *)observe, false, 1, opnd_create_reg(DR_REG_RDI));
        }
    }
    return DR_EMIT_DEFAULT;
}

static void finish(void)
{
    for (unsigned i = 0; i < nblocks; ++i)
    {
        for (unsigned j = blocks[i].start; j < blocks[i].end; ++j)
        {
            counts[addresses[j]] += blocks[i].hits;
        }
    }
    for (unsigned i = 0; i < BUSTER_LIMIT - BUSTER_FIRST; ++i)
    {
        if (counts[i])
        {
            dr_fprintf(out, "%x\t%llu\n", BUSTER_FIRST + i, counts[i]);
        }
    }
    dr_close_file(out);
    for (unsigned i = 0; i < 0x140000; ++i)
    {
        if (static_calls[i] != 0)
        {
            dr_fprintf(STDERR, "%x\t%llu\n", BUSTER_FIRST + i, static_calls[i]);
        }
    }
}

DR_EXPORT void dr_client_main(client_id_t id, int argc, const char **argv)
{
    if (argc != 3 || (out = dr_open_file(argv[1], DR_FILE_WRITE_OVERWRITE)) == INVALID_FILE)
    {
        dr_abort();
    }
    if (dr_sscanf(argv[2], "%lx", &strlen_pc) != 1)
    {
        dr_abort();
    }
    dr_register_exit_event(finish);
    dr_register_bb_event(analyse);
}
