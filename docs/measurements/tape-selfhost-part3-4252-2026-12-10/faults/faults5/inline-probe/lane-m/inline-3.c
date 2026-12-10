// The third of a lane's three units (#4252; inline-1.c says why): its inline definition after inline.h's declaration
// without `inline` is the external one.
inline int lane_inline(int);
#define LANE_NAME lane_inline
#include "inline.h"
inline int lane_inline(int value)
{
    return value + lane_inline_w + 3;
}
