"""Extend the auxiliary driver's open interval back to the original selection boundary."""
from pathlib import Path
p = Path('src/buster/compiler/c_checker_driver.c')
source = p.read_text()
entry = 'static bool check_driver_executable(const CheckProgram* program'
start = '    const uint64_t probe_begin = executable_now();'
select = 'check_clock_mark(stage_clock, CHECK_STAGE_SELECT);'
assert source.count(entry) == source.count(start) == 1
assert source.count(select) == 2
source = source.replace(entry, 'static uint64_t probe_selection_end;\n\n' + entry)
source = source.replace(start, '    const uint64_t probe_begin = probe_selection_end;')
source = source.replace(select, select + '\n                        probe_selection_end = executable_now();')
p.write_text(source)
