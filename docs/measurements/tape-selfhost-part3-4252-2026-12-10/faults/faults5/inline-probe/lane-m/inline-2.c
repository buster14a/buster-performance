// One of a lane's three units (#4252) that read inline.h's declarations after an inline declaration of their own:
// inline.h's declaration without `inline` takes the function's inline-only mark, a symbol older than the declaration's
// record, which can't hold it; so inline-3.c, the third, doesn't replay it and its inline definition, the external one,
// leaves the path as it does alone (tape_cc_inline_definition). This unit's definition has no `inline`.
inline int lane_inline(int);
#define LANE_NAME lane_inline
#include "inline.h"
int lane_inline(int value)
{
    return value + lane_inline_w + 2;
}
