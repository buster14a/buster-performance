# proto.py: puts the prototype's build into the trial tree
import os, re, shutil
S = '/trial/mod4'
T = S + '/tree/'
old = open('/home/user/wt-mod3c/CMakeLists.txt').read().split('\n')


def lines(a, b):
    return '\n'.join(old[a - 1:b]) + '\n'


head = lines(1, 95) + '''set(buster_start_order FALSE)
set(ld_start_order_options "")
if(buster_static)
    list(APPEND buster_host_flags -ffunction-sections)
    list(APPEND buster_flags -ffunction-sections)
    list(APPEND buster_linker_flags -Wl,-z,max-page-size=0x200000)
    include(cmake/BusterStartOrder.cmake)
    set(start_order_list "${CMAKE_SOURCE_DIR}/cmake/BusterStartOrder.txt")
    set(ld_start_order_list "${CMAKE_SOURCE_DIR}/cmake/BusterLdStartOrder.txt")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${start_order_list}" "${ld_start_order_list}" "${CMAKE_SOURCE_DIR}/cmake/BusterStartOrder.cmake")
endif()
if(buster_static AND (buster_lld OR buster_own_linker))
    set(ld_start_order_symbols "${CMAKE_BINARY_DIR}/ld-start-order.symbols")
    buster_start_order_names("${ld_start_order_symbols}" "${ld_start_order_list}" "${start_order_list}")
    set(ld_start_order_options "-Wl,--symbol-ordering-file=${ld_start_order_symbols}" -Wl,--no-warn-symbol-ordering)
endif()
''' + lines(117, 195)
head = head.replace('string(REGEX MATCH "^[^\\n]*" compiler_version', 'string(REGEX MATCH "^[^\\n]*" compiler_version')
body = '''
include(cmake/BusterCodegen.cmake)
buster_build_step()
set(BUSTER_IR_STEP "${CMAKE_BINARY_DIR}/codegen-tools/ir_step")
add_custom_command(OUTPUT "${BUSTER_IR_STEP}"
    COMMAND "${CMAKE_C_COMPILER}" -std=c17 -O2 -Wall -Wextra -Werror "${CMAKE_SOURCE_DIR}/src/buster/tools/codegen/ir_step.c" -o "${BUSTER_IR_STEP}"
    DEPENDS "${CMAKE_SOURCE_DIR}/src/buster/tools/codegen/ir_step.c"
    VERBATIM)
include(cmake/BusterModules.cmake)
buster_precompile()

# Which configurations build the programs that ship as one file: Release, but not a sanitizer's or the fuzzer's.
set(one_file "$<CONFIG:Release>")
if(NOT buster_sanitizer STREQUAL "none" OR buster_fuzz OR BUSTER_UNITY STREQUAL "off")
    set(one_file 0)
elseif(BUSTER_UNITY STREQUAL "on")
    set(one_file 1)
endif()
set(linker_flags -DBUSTER_LD_DAEMON=1 "-DBUSTER_FOREIGN_ARENA_BYTES=(1ull<<36)")

# buster-ld: the longest first.
buster_parts(ld_parts src/buster/unity/buster_ld.c)
buster_object(ld_whole src/buster/unity/buster_ld.c FLAGS ${linker_flags})
set(first src/buster/linker/write_impl.c src/buster/linker/resolve.c src/buster/linker/daemon.c src/buster/linker/import.c src/buster/linker/convert.c src/buster/linker/driver.c)
list(REMOVE_ITEM ld_parts ${first} src/buster/app/ld.c)
set(modules ${first} ${ld_parts})
buster_objects(modules_objects FILES ${modules} FLAGS ${linker_flags})
buster_object(ld_entry src/buster/app/ld.c FLAGS ${linker_flags})
set(ld_objects "$<IF:${one_file},${ld_whole},${ld_entry};${modules_objects}>")

# build/compiler: the tools, the benchmarks as one file each, and the tests with the same modules.
include("${CMAKE_SOURCE_DIR}/cmake/tests.cmake")
buster_objects(tools_objects FILES src/buster/app/tools.c src/buster/app/main.c src/buster/tools/dev/floors_benchmark.c FLAGS ${linker_flags})
buster_objects(tests_objects TEST FILES ${buster_tests} FLAGS ${linker_flags})
buster_object(benchmark_objects src/buster/app/absent.c FLAGS ${linker_flags})
if(buster_sanitizer STREQUAL "none" AND NOT buster_omit_benchmarks)
    buster_objects(real_benchmarks FILES src/buster/unity/benchmark_write.c src/buster/unity/benchmark_resolve.c src/buster/unity/benchmark_link.c src/buster/unity/benchmark_import.c src/buster/unity/benchmark_lane.c FLAGS ${linker_flags})
    set(benchmark_objects "$<IF:$<CONFIG:Develop>,${benchmark_objects},${real_benchmarks}>")
endif()
set(objects ${tools_objects} ${modules_objects} ${tests_objects} "${benchmark_objects}")
'''
link = lines(316, 331).replace('''    if(buster_start_order)
        list(APPEND options "-Wl,-T,${start_order_script}" "-Wl,--symbol-ordering-file=${start_order_symbols}" -Wl,--no-warn-symbol-ordering)
    endif()
''', '') + lines(333, 360)
tail = '''
add_executable(buster-ld EXCLUDE_FROM_ALL ${ld_objects})
set_target_properties(buster-ld PROPERTIES LINKER_LANGUAGE C RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/$<CONFIG>")
target_link_options(buster-ld PRIVATE ${buster_link_mode} ${buster_sanitizer_flags} ${buster_linker_flags} ${ld_start_order_options})
if(buster_static)
    target_link_options(buster-ld PRIVATE -Wl,-e,buster_ld_entry)
    if(buster_own_linker)
        target_link_options(buster-ld PRIVATE -Wl,--startup-applies-irelative)
    endif()
endif()
target_link_libraries(buster-ld PRIVATE ${buster_fuzz_libraries} -Wl,--push-state,--as-needed -lm -Wl,--pop-state -ldl)
set(compiler "${CMAKE_BINARY_DIR}/$<CONFIG>/compiler")
add_executable(compiler_link ${objects})
set_target_properties(compiler_link PROPERTIES OUTPUT_NAME compiler.link)
buster_link(compiler_link)
buster_post_link(compiler_link "${compiler}" OBJECTS ${objects})
add_custom_target(compiler ALL DEPENDS "${compiler}")
buster_editor_database(${modules} src/buster/app/ld.c src/buster/app/main.c ${buster_tests})
''' + lines(443, 492) + lines(493, 508) + '''    buster_link_arguments(own_before own_after)
    add_executable(compiler_own EXCLUDE_FROM_ALL ${objects})
    set_target_properties(compiler_own PROPERTIES OUTPUT_NAME compiler)
    buster_own_link(compiler_own OPTIONS ${own_before} LIBRARIES ${own_after})
    add_executable(buster_ld_own EXCLUDE_FROM_ALL ${ld_objects})
    set_target_properties(buster_ld_own PROPERTIES OUTPUT_NAME buster-ld)
    buster_own_link(buster_ld_own OPTIONS ${buster_link_mode} ${buster_linker_flags} ${ld_start_order_options} -Wl,-e,buster_ld_entry -Wl,--startup-applies-irelative
        LIBRARIES -Wl,--push-state,--as-needed -lm -Wl,--pop-state -ldl)
    add_custom_target(own-linker DEPENDS compiler_own buster_ld_own)
endif()

''' + lines(579, 596) + '''# The files' own IR, which Develop's first step writes.
set(call_graph_units "")
foreach(file IN LISTS modules buster_tests ITEMS src/buster/app/main.c src/buster/app/tools.c src/buster/tools/dev/floors_benchmark.c src/buster/app/absent.c)
    string(REGEX REPLACE "^src/(.*)[.]c$" "\\\\1.ll" name "${file}")
    string(APPEND call_graph_units "${CMAKE_BINARY_DIR}/Develop/objects/${name}\\n")
    list(APPEND captures "${CMAKE_BINARY_DIR}/Develop/objects/${name}")
endforeach()
file(CONFIGURE OUTPUT "${call_graph}/units.txt" CONTENT "${call_graph_units}" @ONLY)
''' + lines(613, 624) + '''buster_capture(src/buster/unity/buster_ld.c "${call_graph}/buster-ld/buster_ld.ll")
''' + lines(627, 659)
open(T + 'CMakeLists.txt', 'w').write(head + body + link + tail)
shutil.copy(S + '/cmake/BusterModules2.cmake', T + 'cmake/BusterModules.cmake')
shutil.copy(S + '/irstep.c', T + 'src/buster/tools/codegen/ir_step.c')
shutil.copy(S + '/system2.h', T + 'src/buster/system.h')
shutil.copy(S + '/after.txt', T + 'src/buster/tools/ci/modules.txt')
shutil.copytree(S + '/cmake/unity', T + 'src/buster/unity', dirs_exist_ok=True)
tests = [l.strip() for l in open(S + '/list-tests')]
cost = {}
for l in open(S + '/t-tests-O0'):
    cost[l.split()[1]] = float(l.split()[0])
tests.sort(key=lambda f: -cost.get(f, 0))
open(T + 'cmake/tests.cmake', 'w').write('set(buster_tests\n' + ''.join('    %s\n' % x for x in tests) + ')\n')
with open(T + 'src/buster/app/absent.c', 'w') as s:
    s.write('#include <stdio.h>\n')
    for x in 'lane_benchmark import_benchmark executable_benchmark foreign_benchmark link_benchmark'.split():
        s.write('int run_%s(int c, char** v);\nint run_%s(int c, char** v) { (void)c; (void)v; puts("not in this build"); return 1; }\n' % (x, x))
