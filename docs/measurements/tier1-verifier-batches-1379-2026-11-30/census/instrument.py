import re, sys
root = sys.argv[1] + "/src/buster/compiler/"
# (file, return type, name, params decl, args, size expr, id)
specs = [
    ("ir.c", "IrCheck", "ir_check_shape", "const IrFunction* f", "f", "f->instruction_count", 1),
    ("ir.c", "IrCheck", "ir_check_rows", "const IrFunction* f", "f", "f->instruction_count", 2),
    ("ir.c", "IrError", "ir_cfg_validated", "const IrFunction* f, Arena* arena, Arena* scratch, IrCfg* result", "f, arena, scratch, result", "f->instruction_count", 3),
    ("ir.c", "IrCheck", "ir_check_dominance", "const IrFunction* f, const IrCfg* cfg, const IrDominance* dominance", "f, cfg, dominance", "f->instruction_count", 4),
    ("ir.c", "IrCheck", "ir_check_joins", "const IrFunction* f, const IrCfg* cfg, Arena* scratch, const IrDominance* dominance", "f, cfg, scratch, dominance", "f->instruction_count", 5),
    ("dominators.c", "DominatorStatus", "dominators_analyze", "Arena* arena, Arena* scratch, const DominatorCfg* cfg, DominatorOptions options, Dominators* result", "arena, scratch, cfg, options, result", "cfg->block_count", 6),
    ("ir_validate.c", "IrCheck", "ir_validate_reachable", "const IrFunction* function, const IrCfg* cfg, const Dominators* tree", "function, cfg, tree", "function->instruction_count", 7),
    ("tier1_liveness.c", "Tier1LivenessError", "tier1_liveness_validate_plan", "const Tier1SelectPlan* plan, Arena* scratch, bool phis", "plan, scratch, phis", "plan->function->instruction_count", 8),
]
files = {}
for f, *_ in specs:
    if f not in files:
        files[f] = open(root + f).read()
for f in files:
    files[f] = '#include "prof1379.h"\n' + files[f]
for f, ret, name, params, args, size, ident in specs:
    text = files[f]
    # the definition: a line starting with static ... name( that is followed by a line '{'
    pattern = re.compile(r'^(static [^\n;]*?\b)' + name + r'(\([^\n]*\))\n\{', re.M)
    m = pattern.search(text)
    assert m, (f, name)
    # find the end of the function: the first '\n}\n' after m.end()
    end = text.index('\n}\n', m.end()) + 3
    definition = text[m.start():end]
    renamed = definition.replace(name + '(', name + '_inner(', 1)
    renamed = renamed.replace('static ', 'static __attribute__((noinline)) ', 1) if 'noinline' not in renamed.split('\n')[0] else renamed
    wrapper = f"""
static {ret} {name}_inner({params});
static __attribute__((noinline, unused)) {ret} {name}({params})
{{
    const uint64_t prof_start = __rdtsc();
    prof1379_depth += 1;
    const {ret} prof_result = {name}_inner({args});
    prof1379_depth -= 1;
    prof1379_add({ident}, __builtin_return_address(0), __rdtsc() - prof_start, {size});
    return prof_result;
}}
"""
    text = text[:m.start()] + renamed + wrapper + text[end:]
    files[f] = text
for f, text in files.items():
    open(root + f, "w").write(text)
print("ok")
