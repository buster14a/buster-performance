// col_trace_early.h: the trace's globals that the generator's own files name (included at c_tape_x86.c's top).
#ifndef COL_TRACE_EARLY_H
#define COL_TRACE_EARLY_H
#include <stdint.h>
typedef struct ColMember ColMember;
struct ColMember
{
    uint32_t type;      // the member's type handle
    uint32_t offset;    // its offset in the record
};
static uint32_t col_member_token = UINT32_MAX; // the member name's token, set where tape_cc_expr calls tape_cc_member
static ColMember* col_members;                 // by token, in the capture run
#endif
