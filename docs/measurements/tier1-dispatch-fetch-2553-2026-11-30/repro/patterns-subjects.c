// #2553: Lua's startfunc, which loads pc and the stack's base from the call's frame before its first fetch, and OP_JMP,
// which moves pc by its instruction's offset before its fetch.
struct patterns_frame
{
    const unsigned int* savedpc;
    long* base;
    long hook;
};

void patterns_frame_hook(const struct patterns_frame* frame, const unsigned int* pc);

__attribute__((noinline)) long patterns_frame(const struct patterns_frame* frame)
{
    static void* const table[] = { &&frame_add, &&frame_push, &&frame_halt, &&frame_jump };
    const unsigned int* pc = frame->savedpc;
    long* base = frame->base;
    long sp = 0;
    unsigned int i = *pc++;
    goto* table[i & 3];
frame_add:
    base[sp - 2] += base[sp - 1];
    sp -= 1;
    i = *pc++;
    goto* table[i & 3];
frame_push:
    base[sp] = (long)(i >> 2);
    sp += 1;
    i = *pc++;
    goto* table[i & 3];
frame_jump:
    pc += (int)i >> 2;
    if (frame->hook != 0)
    {
        patterns_frame_hook(frame, pc);
    }
    i = *pc++;
    goto* table[i & 3];
frame_halt:
    return base[sp - 1];
}

struct patterns_index
{
    int on_error;
    struct patterns_index* next;
};

__attribute__((noinline)) void patterns_relink(struct patterns_index** list)
{
    struct patterns_index** from;
    struct patterns_index* this;
    for (from = list; (this = *from) != 0; from = &this->next)
    {
        struct patterns_index* next;
        if (this->on_error != 5)
        {
            continue;
        }
        while ((next = this->next) != 0 && next->on_error != 5)
        {
            *from = next;
            this->next = next->next;
            next->next = this;
            from = &next->next;
        }
        break;
    }
}
