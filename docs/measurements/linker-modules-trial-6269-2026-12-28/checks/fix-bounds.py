# fix-bounds.py FILE: -r's output keeps the plan of the bounds that it reads after the conversion
import sys
p = sys.argv[1]
t = open(p).read()
old = '''static void foreign_link_build_finish(ForeignLinkBuild* build)
{
    build->output->bounds = &build->bounds;
    foreign_link_version_aliases(build);
'''
new = '''// -r writes its object after the conversion, and reads there where each bounded section stands in its group. The plan that says it is gone by then: it is on
// the conversion's stack and in the scratch memory that the last step gives back. So the output keeps a copy of what -r reads.
static void foreign_link_keep_bounds(ForeignLinkBuild* build)
{
    const ForeignLinkBounds* const plan = &build->bounds;
    build->output->bounds = NULL;
    if (build->result.error == FOREIGN_LINK_ERROR_NONE && build->options.relink && plan->group_count != 0)
    {
        const uint32_t count = plan->group_begin[plan->group_count];
        ForeignLinkBounds* const kept = BUSTER_ARENA_PUSH_ARRAY(build->arena, ForeignLinkBounds, 1);
        uint32_t* const begins = BUSTER_ARENA_PUSH_ARRAY(build->arena, uint32_t, plan->group_count + 1);
        ForeignLinkBound* const sections = BUSTER_ARENA_PUSH_ARRAY(build->arena, ForeignLinkBound, count != 0 ? count : 1);
        if (kept == NULL || begins == NULL || sections == NULL)
        {
            build->result.error = FOREIGN_LINK_ERROR_MEMORY;
        }
        else
        {
            memcpy(begins, plan->group_begin, sizeof(uint32_t) * (plan->group_count + 1));
            memcpy(sections, plan->sections, sizeof(ForeignLinkBound) * count);
            *kept = (ForeignLinkBounds){
                .group_begin = begins,
                .group_count = plan->group_count,
                .sections = sections,
            };
            build->output->bounds = kept;
        }
    }
}

static void foreign_link_build_finish(ForeignLinkBuild* build)
{
    foreign_link_keep_bounds(build);
    foreign_link_version_aliases(build);
'''
if t.count(old) == 0:
    # a trial tree, where a header declares the function
    old = old.replace('static void foreign_link_build_finish', 'void foreign_link_build_finish')
    new = new.replace('static void foreign_link_build_finish', 'void foreign_link_build_finish')
assert t.count(old) == 1, p
open(p, 'w').write(t.replace(old, new))
