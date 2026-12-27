// Insert just before wf_opt_emit_func. Call ke_stream(&e, arena) just after assigning out->refused.
#include <unistd.h>
#include <errno.h>

static void ke_write(const void* data, size_t size)
{
    const unsigned char* p = data;
    while (size != 0u)
    {
        const ssize_t n = write(3, p, size);
        if (n > 0)
        {
            p += n;
            size -= (size_t)n;
        }
        else if (n == 0 || errno != EINTR)
        {
            _exit(80);
        }
    }
}

static void ke_stream(const WfEmit* e, const WfOptIrArena* arena)
{
    const WfOptEmitOut* const out = e->out;
    const uint32_t refused = out->refused != NULL ? (uint32_t)strlen(out->refused) : 0u;
    const uint32_t h[] = {
        e->fn->block_count, out->op_count, out->label_count, out->const_count, out->table_count, out->entry_count,
        e->op_cap, e->label_cap, e->const_cap, e->frame, e->outgoing, refused,
    };
    ke_write(h, sizeof(h));
    ke_write(&arena->used, sizeof(arena->used));
    if (out->refused == NULL)
    {
        ke_write(out->ops, (size_t)out->op_count * sizeof(*out->ops));
        ke_write(out->block_label, (size_t)e->fn->block_count * sizeof(*out->block_label));
        ke_write(out->label_op, (size_t)out->label_count * sizeof(*out->label_op));
        ke_write(out->consts, (size_t)out->const_count * sizeof(*out->consts));
        ke_write(out->tables, (size_t)out->table_count * sizeof(*out->tables));
        ke_write(out->entries, (size_t)out->entry_count * sizeof(*out->entries));
    }
    else
    {
        ke_write(out->refused, refused);
    }
}
