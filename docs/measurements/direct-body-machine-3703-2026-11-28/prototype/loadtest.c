#include "rec.h"
int main(int argc, char** argv)
{
    Recording r;
    const bool ok = recording_load(&r, argv[1]);
    printf("ok %d: %u tokens, %u gen records, %u ctypes, %u members, %u idents\n", ok, r.count, r.gen_count, r.ctype_count, r.member_count, r.ident_count);
    printf("bodies %u, expressions %u (%llu tokens), events %u\n", r.body_count, r.expr_count, (unsigned long long)r.expr_tokens, r.event_count);
    printf("leaves %u: facts corrected from a use: %u for the marks or misc alone, %u for more; %u uses of another binding than the replay's\n",
           r.leaves, r.leaf_fixes_marks, r.leaf_fixes_other, r.leaf_binding_mismatch);
    uint32_t pre = 0, own = 0, by_what[16] = { 0 };
    for (uint32_t b = 0; b < r.body_count; b += 1) { pre += r.bodies[b].pre_count; own += r.bodies[b].event_count; }
    for (uint32_t e = 0; e < r.event_count; e += 1) { by_what[r.events[e].what & 15u] += 1; }
    printf("events before bodies %u, in bodies %u; binds %u, symsets %u, unbinds %u, tag binds %u, corrections %u\n", pre, own, by_what[DG_BIND], by_what[DG_SYMSET], by_what[DG_UNBIND], by_what[DG_TAGBIND], by_what[0]);
    return 0;
}
