// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Command-line process with one engine. Cold storage is zero-fill. The
// ring and preprocessor see the same columns through engine aliases.
typedef struct AddressSpace AddressSpace;
struct AddressSpace
{
    WfBind binds[BUSTER_WF_MAX_IDENTS];
    uint8_t space0[3 * 64];
    uint16_t ident_ty_extra[BUSTER_WF_MAX_IDENTS];
    uint8_t space1[3 * 64];
    uint16_t macro_of_ident[BUSTER_WF_MAX_IDENTS];
    uint8_t space2[3 * 64];
    WfMacFast mac_fast_id[BUSTER_WF_MAX_IDENTS];
    uint8_t space3[3 * 64];
    uint32_t ident_str_off[BUSTER_WF_MAX_IDENTS];
    uint8_t space4[3 * 64];
    uint16_t ident_str_len[BUSTER_WF_MAX_IDENTS];
    uint8_t space5[3 * 64];
    uint32_t ident_sym_idx[BUSTER_WF_MAX_IDENTS];
    uint8_t space6[3 * 64];
    uint32_t tag_struct_id[BUSTER_WF_MAX_IDENTS];
    uint8_t space7[3 * 64];
    uint32_t ident_mac_ver[BUSTER_WF_MAX_IDENTS];
    uint8_t space8[3 * 64];
    uint32_t ident_asm_off[BUSTER_WF_MAX_IDENTS];
    uint8_t space9[3 * 64];
    uint16_t fn_proto_idx[BUSTER_WF_MAX_IDENTS];
    uint8_t space10[3 * 64];
    uint64_t macro_def_hash[BUSTER_WF_MAX_MACROS];
    uint8_t space11[3 * 64];
    WfMacro macros[BUSTER_WF_MAX_MACROS];
    uint8_t space12[3 * 64];
    WfMacFast mac_fast[BUSTER_WF_MAX_MACROS];
    uint8_t space13[3 * 64];
    uint32_t macro_flat_dep[BUSTER_WF_MAX_MACROS];
    uint8_t space14[3 * 64];
    uint32_t macro_ident_id[BUSTER_WF_MAX_MACROS];
    uint8_t space15[3 * 64];
    uint32_t macro_pdep[BUSTER_WF_MAX_MACROS];
    uint8_t space16[3 * 64];
};

_Alignas(4096) static AddressSpace address_space;
static bool address_space_used;

#if BUSTER_ATLAS_CHECK
#define BUSTER_ATLAS_CELL(e, f) ((e)->f == address_space.f ? address_space.f : (__builtin_trap(), (e)->f))
#elif BUSTER_ATLAS_INDIRECT
#define BUSTER_ATLAS_CELL(e, f) ((e)->f)
#else
#define BUSTER_ATLAS_CELL(e, f) ((void)(e), address_space.f)
#endif
