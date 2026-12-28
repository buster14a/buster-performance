# dump.py PRESPLIT.C OUT.C: src/buster/tools/codegen/presplit.c, whose --report also writes each file's hash (H) and each function's file, line, the
# file and place in its run that decide its part, cost, whether it is optnone, may be read by other parts or stays in part 0, its part, name and
# callees (F). It splits exactly as before. Build OUT.C as CMake builds presplit.c.
import sys
t=open(sys.argv[1]).read()
def once(a,b):
    global t
    assert t.count(a)==1,(t.count(a),a[:70]); t=t.replace(a,b)
once("    LLVMValueRef function;\n    uint64_t cost;\n","    LLVMValueRef function;\n    uint64_t cost;\n    uint32_t root_file;\n    uint32_t offset;\n")
once("        before += entry->inert ?","        entry->root_file = file;\n        entry->offset = slice % source->run;\n        before += entry->inert ?")
once("                plan->functions[i].part = plan->functions[root].part;\n","                plan->functions[i].part = plan->functions[root].part;\n                plan->functions[i].root_file = plan->functions[root].root_file;\n                plan->functions[i].offset = plan->functions[root].offset;\n")
once('''static void presplit_report(const PresplitPlan* plan)
{
''','''static void presplit_report(const PresplitPlan* plan)
{
    for (uint32_t i = 0; i < plan->file_count; i += 1)
    {
        fprintf(stderr, "H %u %llu %.*s\\n", i, (unsigned long long)plan->files[i].hash, (int)plan->files[i].length, plan->files[i].name);
    }
    for (uint32_t i = 0; i < plan->function_count; i += 1)
    {
        const PresplitFunction* entry = &plan->functions[i];
        if (entry->defined)
        {
            size_t length = 0;
            const char* name = LLVMGetValueName2(entry->function, &length);
            fprintf(stderr, "F %u %u %u %u %u %llu %d %d %d %u %.*s", i, entry->file, entry->line, entry->root_file, entry->offset, (unsigned long long)entry->cost, entry->inert, entry->importable, entry->pinned, entry->part, (int)length, name);
            for (uint32_t c = 0; c < entry->callee_count; c += 1)
            {
                fprintf(stderr, " %u", entry->callees[c]);
            }
            fputc('\\n', stderr);
        }
    }
''')
open(sys.argv[2],'w').write(t)
