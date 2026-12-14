"""Add read-only monotonic timestamps at the static driver's existing stage boundaries.
Use only for an auxiliary compiler built from the same source. The primary evidence uses the original binary.
"""
from pathlib import Path
p=Path('src/buster/compiler/c_checker_driver.c')
s=p.read_text()
a=s.index('static bool check_driver_executable(const CheckProgram* program')
a=s.index('    (void)scalar;',a)
b=s.index('        if (again && cached)',a)
part=s[a:b]
for old,new in [
    ('    (void)scalar;', '    (void)scalar;\n    const uint64_t probe_begin = executable_now();'),
    ('        check_clock_mark(stage_clock, CHECK_STAGE_RUNTIME);', '        const uint64_t probe_open = executable_now();\n        check_clock_mark(stage_clock, CHECK_STAGE_RUNTIME);'),
    ('        check_clock_mark(stage_clock, CHECK_STAGE_DEBUG);', '        check_clock_mark(stage_clock, CHECK_STAGE_DEBUG);\n        const uint64_t probe_after_emission = executable_now();'),
    ('        check_clock_mark(stage_clock, CHECK_STAGE_EXECUTABLE);','        const uint64_t probe_bound = executable_now();\n        check_clock_mark(stage_clock, CHECK_STAGE_EXECUTABLE);\n        const uint64_t probe_write_begin = executable_now();'),
    ('        check_clock_mark(stage_clock, CHECK_STAGE_WRITE);','''        const uint64_t probe_written = executable_now();
        check_clock_mark(stage_clock, CHECK_STAGE_WRITE);
        if (attempt == 0 && valid && runtime_kind == RUNTIME_KIND_STATIC)
        {
            fprintf(stderr, "plain-link-ns\\t%llu\\t%llu\\t%llu\\n", (unsigned long long)(probe_open - probe_begin),
                    (unsigned long long)(probe_bound - probe_after_emission), (unsigned long long)(probe_written - probe_write_begin));
        }''')]:
    assert part.count(old)==1,old
    part=part.replace(old,new)
p.write_text(s[:a]+part+s[b:])
