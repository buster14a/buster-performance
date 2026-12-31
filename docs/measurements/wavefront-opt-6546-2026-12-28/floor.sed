# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Apply after views.sed for the three RAD units.
/s->name_count += 1u;/i\
        fprintf(stderr, "floor %u %u %u %u %u %u %u %u\\n", s->name_count, s->fn_count, id, s->name_floor, s->name_max, eng->ident_count, s->name_is[id] != 0u, s->name_marked);
/s->name_stored = s->name_count;/a\
    fprintf(stderr, "seen %u %u %u %u %u %u %u\\n", s->fn_count, s->name_floor, s->name_max, eng->ident_count, s->name_top, s->name_marked, s->name_count);
