// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Standalone fault injection for the optimizing compiler's object commit.
#define _GNU_SOURCE
#define BUSTER_WF_ENABLE_TRACE 0
#define BUSTER_WF_OPT 1
#define BUSTER_WF_IR_SINK 1
#define BUSTER_WF_OPT_CODEGEN 1
#include <buster/compiler/unit.c>
#include <buster/compiler/opt/codegen.c>
#include <assert.h>

static WfEngine e;
static WfOptCodegen cg;

int main(void)
{
    WfObjSym objects[2] = { 0 };
    uint32_t ids[16] = { 0 };
    WfObjReloc relocations[8] = { 0 };
    uint8_t bytes[256] = { 7, 8, 9 };
    uint8_t init[4] = { 31, 32, 33, 34 };
    uint32_t placing[3] = { 0 };
    uint32_t homed[3] = { 0 };
    WfOptHome homes[3] = { 0 };
    WfOptSymbol symbols[6] = { 0 };
    WfOptFnDesc fn = { 0 };
    WfOptEmitOut emit = { 0 };
    WfOptEncResult result = { .reloc_count = 3u };
    WfOptEncReloc rel[3] = { { .sym_idx = 3u }, { .sym_idx = 4u }, { .sym_idx = 5u } };
    e.syms = objects;
    e.sym_count = 2u;
    e.ident_sym_idx = ids;
    e.relocs = relocations;
    e.reloc_count = 1u;
    e.reloc_cap = 8u;
    e.data_sec = bytes;
    e.data_cap = sizeof(bytes);
    e.data_used = 3u;
    e.data_align = 1u;
    cg.mc.first_object = 2u;
    cg.mc.object_end = 3u;
    cg.mc.sym_rodata = BUSTER_WF_IR_SYM_NONE;
    cg.mod.sym_count = 6u;
    cg.mod.sym_cap = 6u;
    cg.mod.str_pool = "x";
    cg.mod.syms = symbols;
    cg.mod.data_pool = init;
    cg.mod.data_used = 4u;
    cg.placing = placing;
    cg.homed = homed;
    cg.homes = homes;
    cg.home_cap = 3u;
    symbols[3] = (WfOptSymbol){ .kind = WF_IR_SYM_GLOBAL_DATA, .align = 8u, .data_size = 4u };
    symbols[4] = (WfOptSymbol){ .kind = WF_IR_SYM_GLOBAL_BSS, .align = 8u, .data_size = 4u };
    symbols[5] = (WfOptSymbol){ .kind = WF_IR_SYM_GLOBAL_DATA, .align = 8u, .data_size = 5u };
    assert(wf_opt_codegen_known_home(&cg, 2u).sym == 1u);
    for (unsigned i = 0u; i < 2u; ++i)
    {
        cg.why = NULL;
        rel[2].sym_idx = i == 0u ? 1u : 5u;
        wf_opt_codegen_append(&cg, &e, &fn, &emit, NULL, NULL, &result, rel, 0u);
        assert(cg.why != NULL);
        assert(strcmp(cg.why, i == 0u ? "an imported symbol without an object home" :
                      "a global without an object home or initializer bytes") == 0);
        // A failed post-import slot joins the rollback list too. An imported ID has no slot.
        assert(cg.homed_count == 2u + i && homed[0] == 0u && homed[1] == 1u);
        assert(i == 0u || homed[2] == 2u);
        assert(e.data_used == 3u && e.data_align == 1u && e.bss_used == 0u && e.bss_align == 0u);
        assert(e.reloc_count == 1u && e.sym_count == 2u && e.data_reloc_count == 0u);
        assert(bytes[0] == 7u && bytes[1] == 8u && bytes[2] == 9u && bytes[8] == 0u && bytes[11] == 0u);
        assert(homes[0].sym == 0u && homes[0].off == 0u && homes[1].sym == 0u && homes[2].sym == 0u);
        assert(wf_opt_codegen_known_home(&cg, 2u).sym == 1u);
        printf("PASS after placing two later symbols and refusing %s\n", cg.why);
    }
    return 0;
}
