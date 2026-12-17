#!/usr/bin/env python3
"""Generate disposable instrumented wavefront probe sources from clean buster checkout."""
import os, shutil, subprocess, sys

buster = sys.argv[1]
probe_dir = sys.argv[2]
header_src = sys.argv[3]

os.makedirs(probe_dir, exist_ok=True)
shutil.copy2(header_src, os.path.join(probe_dir, "wf_census_probe.h"))

# Copy the three files we minimally hook into probe_dir (keeping buster checkout 100% untouched).
cwf_src = os.path.join(buster, "src/buster/compiler/c_wavefront.c")
wfcc_src = os.path.join(buster, "tools/wavefront/wf_cc.c")
wfstart_src = os.path.join(buster, "tools/wavefront/wf_cc_start.c")
wfcli_src = os.path.join(buster, "tools/wavefront/wf_cli.c")

shutil.copy2(wfcli_src, os.path.join(probe_dir, "wf_cli.c"))

with open(cwf_src, "r") as f:
    cwf = f.read()

# 1. Include hook header right after c_wavefront_base.h and predefs
anchor = '#include "buster/compiler/c_wavefront_predefs_baked.h"\n#endif\n'
assert anchor in cwf, "anchor not found in c_wavefront.c"
cwf = cwf.replace(anchor, anchor + '#include "wf_census_probe.h"\n', 1)

# 2. Instrument every wf_grow_*_cold right before `ok = true;`
grow_hooks = [
    (
        "            eng->ident_cap = ncap;\n            ok = true;\n",
        "            eng->ident_cap = ncap;\n"
        "            wf_c_log_grow(\"wf_grow_ident_tables_cold\", old_cap, ncap, live,\n"
        "                          (uint64_t)ncap * (sizeof(WfBind)+sizeof(WfMacFast)+20u+6u+1u),\n"
        "                          (uint64_t)live * (sizeof(WfBind)+sizeof(WfMacFast)+20u+6u+1u),\n"
        "                          eng->grow_slab.used, (uint8_t)((uintptr_t)n_binds >= (uintptr_t)eng->grow_slab.base && (uintptr_t)n_binds < (uintptr_t)eng->grow_slab.base + eng->grow_slab.size));\n"
        "            ok = true;\n"
    ),
    (
        "            eng->str_pool = np;\n            eng->str_pool_cap = ncap;\n",
        "            wf_c_log_grow(\"wf_grow_str_pool_cold\", eng->str_pool_cap, ncap, eng->str_pool_used,\n"
        "                          abytes, eng->str_pool_used, eng->grow_slab.used,\n"
        "                          (uint8_t)((uintptr_t)np >= (uintptr_t)eng->grow_slab.base && (uintptr_t)np < (uintptr_t)eng->grow_slab.base + eng->grow_slab.size));\n"
        "            eng->str_pool = np;\n            eng->str_pool_cap = ncap;\n"
    ),
    (
        "            eng->macro_cap = ncap;\n            ok = true;\n",
        "            eng->macro_cap = ncap;\n"
        "            wf_c_log_grow(\"wf_grow_macro_tables_cold\", old_cap, ncap, live,\n"
        "                          (uint64_t)ncap * (sizeof(WfMacro)+sizeof(WfMacFast)+8u+12u),\n"
        "                          (uint64_t)live * (sizeof(WfMacro)+sizeof(WfMacFast)+8u+12u),\n"
        "                          eng->grow_slab.used, (uint8_t)((uintptr_t)n_macs >= (uintptr_t)eng->grow_slab.base && (uintptr_t)n_macs < (uintptr_t)eng->grow_slab.base + eng->grow_slab.size));\n"
        "            ok = true;\n"
    ),
    (
        "            eng->relocs = nr;\n            eng->reloc_cap = ncap;\n",
        "            wf_c_log_grow(\"wf_grow_relocs_cold\", eng->reloc_cap, ncap, eng->reloc_count,\n"
        "                          (uint64_t)(ncap + 16u) * sizeof(WfObjReloc), (uint64_t)eng->reloc_count * sizeof(WfObjReloc),\n"
        "                          eng->grow_slab.used, (uint8_t)((uintptr_t)nr >= (uintptr_t)eng->grow_slab.base && (uintptr_t)nr < (uintptr_t)eng->grow_slab.base + eng->grow_slab.size));\n"
        "            eng->relocs = nr;\n            eng->reloc_cap = ncap;\n"
    ),
    (
        "            eng->data_relocs = nr;\n            eng->data_reloc_cap = ncap;\n",
        "            wf_c_log_grow(\"wf_grow_data_relocs_cold\", eng->data_reloc_cap, ncap, eng->data_reloc_count,\n"
        "                          (uint64_t)ncap * sizeof(WfObjReloc), (uint64_t)eng->data_reloc_count * sizeof(WfObjReloc),\n"
        "                          eng->grow_slab.used, (uint8_t)((uintptr_t)nr >= (uintptr_t)eng->grow_slab.base && (uintptr_t)nr < (uintptr_t)eng->grow_slab.base + eng->grow_slab.size));\n"
        "            eng->data_relocs = nr;\n            eng->data_reloc_cap = ncap;\n"
    ),
    (
        "            eng->patches = np;\n            eng->patch_cap = ncap;\n",
        "            wf_c_log_grow(\"wf_grow_patches_cold\", eng->patch_cap, ncap, eng->patch_count,\n"
        "                          (uint64_t)(ncap + 16u) * sizeof(WfBranchPatch), (uint64_t)eng->patch_count * sizeof(WfBranchPatch),\n"
        "                          eng->grow_slab.used, (uint8_t)((uintptr_t)np >= (uintptr_t)eng->grow_slab.base && (uintptr_t)np < (uintptr_t)eng->grow_slab.base + eng->grow_slab.size));\n"
        "            eng->patches = np;\n            eng->patch_cap = ncap;\n"
    ),
    (
        "            eng->sym_remap = nrm;\n            eng->sym_cap = ncap;\n",
        "            wf_c_log_grow(\"wf_grow_syms_cold\", eng->sym_cap, ncap, eng->sym_count,\n"
        "                          (uint64_t)ncap * (sizeof(WfObjSym) + sizeof(uint32_t)), (uint64_t)eng->sym_count * sizeof(WfObjSym),\n"
        "                          eng->grow_slab.used, (uint8_t)((uintptr_t)ns >= (uintptr_t)eng->grow_slab.base && (uintptr_t)ns < (uintptr_t)eng->grow_slab.base + eng->grow_slab.size));\n"
        "            eng->sym_remap = nrm;\n            eng->sym_cap = ncap;\n"
    ),
    (
        "            eng->fn_sigs = nf;\n            eng->fn_sig_cap = ncap;\n",
        "            wf_c_log_grow(\"wf_grow_fn_sigs_cold\", eng->fn_sig_cap, ncap, eng->fn_sig_count + 1u,\n"
        "                          (uint64_t)ncap * sizeof(WfFnSig), (uint64_t)(eng->fn_sig_count + 1u) * sizeof(WfFnSig),\n"
        "                          eng->grow_slab.used, (uint8_t)((uintptr_t)nf >= (uintptr_t)eng->grow_slab.base && (uintptr_t)nf < (uintptr_t)eng->grow_slab.base + eng->grow_slab.size));\n"
        "            eng->fn_sigs = nf;\n            eng->fn_sig_cap = ncap;\n"
    ),
    (
        "            eng->lazy_protos = nlp;\n            eng->lazy_proto_cap = ncap;\n",
        "            wf_c_log_grow(\"wf_grow_lazy_protos_cold\", eng->lazy_proto_cap, ncap, eng->lazy_proto_count + 1u,\n"
        "                          (uint64_t)ncap * sizeof(WfLazyProto), (uint64_t)(eng->lazy_proto_count + 1u) * sizeof(WfLazyProto),\n"
        "                          eng->grow_slab.used, (uint8_t)((uintptr_t)nlp >= (uintptr_t)eng->grow_slab.base && (uintptr_t)nlp < (uintptr_t)eng->grow_slab.base + eng->grow_slab.size));\n"
        "            eng->lazy_protos = nlp;\n            eng->lazy_proto_cap = ncap;\n"
    ),
    (
        "            eng->lazy_structs = nls;\n            eng->struct_cap = ncap;\n",
        "            wf_c_log_grow(\"wf_grow_structs_cold\", eng->struct_cap, ncap, live,\n"
        "                          (uint64_t)ncap * (sizeof(WfStructInfo) + sizeof(WfLazyStruct)),\n"
        "                          (uint64_t)live * (sizeof(WfStructInfo) + sizeof(WfLazyStruct)),\n"
        "                          eng->grow_slab.used, (uint8_t)((uintptr_t)ns >= (uintptr_t)eng->grow_slab.base && (uintptr_t)ns < (uintptr_t)eng->grow_slab.base + eng->grow_slab.size));\n"
        "            eng->lazy_structs = nls;\n            eng->struct_cap = ncap;\n"
    ),
    (
        "            eng->struct_fields = nf;\n            eng->struct_field_cap = ncap;\n",
        "            wf_c_log_grow(\"wf_grow_struct_fields_cold\", eng->struct_field_cap, ncap, eng->struct_field_count + 1u,\n"
        "                          (uint64_t)ncap * sizeof(WfStructField), (uint64_t)(eng->struct_field_count + 1u) * sizeof(WfStructField),\n"
        "                          eng->grow_slab.used, (uint8_t)((uintptr_t)nf >= (uintptr_t)eng->grow_slab.base && (uintptr_t)nf < (uintptr_t)eng->grow_slab.base + eng->grow_slab.size));\n"
        "            eng->struct_fields = nf;\n            eng->struct_field_cap = ncap;\n"
    ),
    (
        "            eng->pp_tok_data = nd;\n            eng->pp_tok_cap = ncap;\n",
        "            wf_c_log_grow(\"wf_grow_pp_toks_cold\", eng->pp_tok_cap, ncap, live,\n"
        "                          (uint64_t)(ncap + 64u) * 7u, (uint64_t)live * 7u,\n"
        "                          eng->grow_slab.used, (uint8_t)((uintptr_t)nd >= (uintptr_t)eng->grow_slab.base && (uintptr_t)nd < (uintptr_t)eng->grow_slab.base + eng->grow_slab.size));\n"
        "            eng->pp_tok_data = nd;\n            eng->pp_tok_cap = ncap;\n"
    ),
    (
        "            eng->lazy_tok_d = nd;\n            eng->lazy_tok_cap = ncap;\n",
        "            wf_c_log_grow(\"wf_grow_lazy_toks_cold\", eng->lazy_tok_cap, ncap, live,\n"
        "                          (uint64_t)(ncap + 64u) * 5u, (uint64_t)live * 5u,\n"
        "                          eng->grow_slab.used, (uint8_t)((uintptr_t)nd >= (uintptr_t)eng->grow_slab.base && (uintptr_t)nd < (uintptr_t)eng->grow_slab.base + eng->grow_slab.size));\n"
        "            eng->lazy_tok_d = nd;\n            eng->lazy_tok_cap = ncap;\n"
    ),
    (
        "            eng->pp_tmpls = nt;\n            eng->pp_tmpl_cap = ncap;\n",
        "            wf_c_log_grow(\"wf_grow_pp_tmpls_cold\", eng->pp_tmpl_cap, ncap, eng->pp_tmpl_used,\n"
        "                          (uint64_t)ncap * sizeof(WfPpTmpl), (uint64_t)eng->pp_tmpl_used * sizeof(WfPpTmpl),\n"
        "                          eng->grow_slab.used, (uint8_t)((uintptr_t)nt >= (uintptr_t)eng->grow_slab.base && (uintptr_t)nt < (uintptr_t)eng->grow_slab.base + eng->grow_slab.size));\n"
        "            eng->pp_tmpls = nt;\n            eng->pp_tmpl_cap = ncap;\n"
    ),
    (
        "            eng->pp_bc = nb;\n            eng->pp_bc_cap = ncap;\n",
        "            wf_c_log_grow(\"wf_grow_pp_bc_cold\", eng->pp_bc_cap, ncap, eng->pp_bc_used,\n"
        "                          (uint64_t)ncap * sizeof(uint32_t), (uint64_t)eng->pp_bc_used * sizeof(uint32_t),\n"
        "                          eng->grow_slab.used, (uint8_t)((uintptr_t)nb >= (uintptr_t)eng->grow_slab.base && (uintptr_t)nb < (uintptr_t)eng->grow_slab.base + eng->grow_slab.size));\n"
        "            eng->pp_bc = nb;\n            eng->pp_bc_cap = ncap;\n"
    ),
    (
        "            eng->pp_plan_deps = np;\n            eng->pp_plan_dep_cap = ncap;\n",
        "            wf_c_log_grow(\"wf_grow_pp_plan_deps_cold\", eng->pp_plan_dep_cap, ncap, eng->pp_plan_dep_used,\n"
        "                          (uint64_t)ncap * sizeof(WfPlanDep), (uint64_t)eng->pp_plan_dep_used * sizeof(WfPlanDep),\n"
        "                          eng->grow_slab.used, (uint8_t)((uintptr_t)np >= (uintptr_t)eng->grow_slab.base && (uintptr_t)np < (uintptr_t)eng->grow_slab.base + eng->grow_slab.size));\n"
        "            eng->pp_plan_deps = np;\n            eng->pp_plan_dep_cap = ncap;\n"
    ),
    (
        "                eng->inl_defs = nd;\n                eng->inl_def_cap = ncap;\n",
        "                wf_c_log_grow(\"wf_grow_inl_defs_cold\", eng->inl_def_cap, ncap, eng->inl_def_count,\n"
        "                              (uint64_t)ncap * sizeof(WfDeferredInline), (uint64_t)eng->inl_def_count * sizeof(WfDeferredInline),\n"
        "                              eng->grow_slab.used, (uint8_t)((uintptr_t)nd >= (uintptr_t)eng->grow_slab.base && (uintptr_t)nd < (uintptr_t)eng->grow_slab.base + eng->grow_slab.size));\n"
        "                eng->inl_defs = nd;\n                eng->inl_def_cap = ncap;\n"
    ),
    (
        "                eng->inl_kind = nk;\n                eng->inl_tok_cap = ncap;\n",
        "                wf_c_log_grow(\"wf_grow_inl_toks_cold\", eng->inl_tok_cap, ncap, eng->inl_tok_used,\n"
        "                              (uint64_t)ncap * 5u, (uint64_t)eng->inl_tok_used * 5u,\n"
        "                              eng->grow_slab.used, (uint8_t)((uintptr_t)nd >= (uintptr_t)eng->grow_slab.base && (uintptr_t)nd < (uintptr_t)eng->grow_slab.base + eng->grow_slab.size));\n"
        "                eng->inl_kind = nk;\n                eng->inl_tok_cap = ncap;\n"
    ),
]

for old, new in grow_hooks:
    assert cwf.count(old) == 1, f"Expected 1 occurrence of:\n{old}\ngot {cwf.count(old)}"
    cwf = cwf.replace(old, new, 1)

with open(os.path.join(probe_dir, "c_wavefront_probe.c"), "w") as f:
    f.write(cwf)

with open(wfstart_src, "r") as f:
    wfs = f.read()

old_start = "    wf_cc_entry_sp = entry_sp;\n"
new_start = "    wf_cc_entry_sp = entry_sp;\n    wf_c_envp = (char**)(entry_sp + 1u + entry_sp[0] + 1u);\n"
assert wfs.count(old_start) == 1
wfs = wfs.replace(old_start, new_start, 1)
with open(os.path.join(probe_dir, "wf_cc_start_probe.c"), "w") as f:
    f.write(wfs)

with open(wfcc_src, "r") as f:
    wfcc = f.read()

wfcc = wfcc.replace('#include "buster/compiler/c_wavefront.c"', '#include "c_wavefront_probe.c"', 1)
wfcc = wfcc.replace('#include "wf_cc_start.c"', '#include "wf_cc_start_probe.c"', 1)

# Update HWM right after each unit's write succeeds
old_unit_end = "                        break;\n                    }\n                }\n                if (!done)\n"
new_unit_end = "                        break;\n                    }\n                    wf_c_note_unit(&eng);\n                }\n                if (!done)\n"
assert wfcc.count(old_unit_end) == 1
wfcc = wfcc.replace(old_unit_end, new_unit_end, 1)

# Dump census right before _exit(0)
old_exit = "                    _exit(0);\n"
new_exit = "                    wf_census_dump(&eng, cli, sizeof(*cli), wf_cc_prebuf, sizeof(wf_cc_prebuf), init_flags, wf_c_envp);\n                    _exit(0);\n"
assert wfcc.count(old_exit) == 1
wfcc = wfcc.replace(old_exit, new_exit, 1)

with open(os.path.join(probe_dir, "wf_cc_probe.c"), "w") as f:
    f.write(wfcc)

print("Generated disposable census probe sources cleanly.")
