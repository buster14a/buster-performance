# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
#
# The build of build/cmake/VARIANT/CONFIG/compiler: Ninja Multi-Config, Debug, Release and Develop in one tree per
# toolchain and variant (CMakePresets.json, build.sh). docs/commands/build.md has the configurations, the settings, the
# targets and the outputs. cmake/BusterSettings.cmake holds the sources and the flags; this file applies them.

cmake_minimum_required(VERSION 3.25)

# Debug, Release and Develop, and Develop when a build names no configuration, as ./build.sh builds (Release where a
# tree has no Develop). Release is the configuration every timing measures.
if(NOT DEFINED CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_CONFIGURATION_TYPES "Debug;Release;Develop" CACHE STRING "The configurations: any of Debug, Release and Develop")
endif()
if(NOT DEFINED CMAKE_DEFAULT_BUILD_TYPE)
    if("Develop" IN_LIST CMAKE_CONFIGURATION_TYPES)
        set(CMAKE_DEFAULT_BUILD_TYPE Develop CACHE STRING "The configuration a build that names none builds")
    else()
        set(CMAKE_DEFAULT_BUILD_TYPE Release CACHE STRING "The configuration a build that names none builds")
    endif()
endif()

# The flags are the build description's alone. Clear the cache before project() enables C and compiles/links its
# probes: clearing normal variables afterwards is too late for CFLAGS, LDFLAGS or flags from -D/the existing cache.
# Defining every entry also prevents CMake's defaults (Release's -DNDEBUG among them) from being initialized.
# Compiler identification reads CFLAGS itself when CMAKE_C_FLAGS is empty, even with that cache entry defined.
set(ENV{CFLAGS} "")
set(ENV{LDFLAGS} "")
foreach(suffix "" _DEBUG _RELEASE _RELWITHDEBINFO _MINSIZEREL)
    set(CMAKE_C_FLAGS${suffix} "" CACHE STRING "Unused: the build description supplies the C flags" FORCE)
    set(CMAKE_EXE_LINKER_FLAGS${suffix} "" CACHE STRING "Unused: the build description supplies the linker flags" FORCE)
endforeach()

# The measurement product's optional root applies to CMake's compiler probes too. Host-side codegen helpers use
# explicit Clang commands without these target flags; they must run on the preparation CPU.
include(cmake/BusterSettings.cmake)
set(BUSTER_SYSROOT "" CACHE PATH "An immutable Linux/x86-64 build root; empty uses the build host")
set(BUSTER_GCC_TOOLCHAIN "" CACHE PATH "The GCC prefix within BUSTER_SYSROOT; empty selects its usr directory")
buster_settings_sysroot()
set(CMAKE_SYSROOT "${buster_sysroot}")
set(CMAKE_C_COMPILER_EXTERNAL_TOOLCHAIN "${buster_gcc_toolchain}")
set(CMAKE_C_COMPILER_TARGET "${buster_sysroot_target}")
if(NOT buster_sysroot STREQUAL "")
    # This root carries the compiler's static runtime. A default dynamic CMake probe would require a second runtime
    # closure before Buster's link policy is selected. Compile/archive probes suffice; settings_tools below verifies
    # every required static link input resolves inside this root, and the product's actual link must still succeed.
    set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
endif()

project(buster LANGUAGES C)

if(NOT CMAKE_GENERATOR STREQUAL "Ninja Multi-Config")
    message(FATAL_ERROR "buster: configure with -G \"Ninja Multi-Config\" (CMakePresets.json and build.sh do)")
endif()
if(NOT CMAKE_C_COMPILER_ID STREQUAL "Clang")
    message(FATAL_ERROR "buster: the compiler builds with Clang, not ${CMAKE_C_COMPILER_ID} (${CMAKE_C_COMPILER})")
endif()
foreach(config IN LISTS CMAKE_CONFIGURATION_TYPES)
    if(NOT config MATCHES "^(Debug|Release|Develop)$")
        message(FATAL_ERROR "buster: CMAKE_CONFIGURATION_TYPES may hold Debug, Release and Develop, not ${config}")
    endif()
endforeach()

# The settings, which build.sh takes from its environment variables of the same names (docs/commands/build.md). An
# empty value is the default, but for BUSTER_DEBUG_INFO and BUSTER_LINKER.
set(BUSTER_HOST_ARCH native CACHE STRING "The host ISA: clang's -march with AVX-512 and isa.h's extensions (native, ...), or znver5 or vector, the Zen 5 version's flags")
set(BUSTER_DEBUG_INFO 1 CACHE STRING "1: Release has -g; 0: Release has no debug information")
set(BUSTER_LINKER auto CACHE STRING "auto, system, wild, mold, lld, bfd or an absolute path")
set(BUSTER_BUILD_DEFINES "" CACHE STRING "Arguments every unit's compile adds, split on whitespace")
set(BUSTER_SANITIZER "" CACHE STRING "none, address, undefined, thread or memory; empty: address when fuzzing, else none")
set(BUSTER_SANITIZER_OPTIMIZATION 3 CACHE STRING "A sanitizer build's Release optimization level: 1, 2 or 3")
set(BUSTER_FUZZ_AVAILABLE 0 CACHE STRING "1 builds in libFuzzer and the --fuzz driver")
set(BUSTER_FUZZ_ENTRY "" CACHE FILEPATH "The fuzzing entry's C file (src/tests/fuzz.c when empty)")
set(BUSTER_OMIT_BENCHMARKS 0 CACHE STRING "1 leaves the benchmark units a sanitizer tree leaves out of every configuration's executable (a -nobench tree)")
set(BUSTER_PARALLEL_CODEGEN auto CACHE STRING "auto, 1 or 0: the two longest Release units' native code, and Develop's units, in parallel parts")
set(BUSTER_CI_OBJECT_LAUNCHER "" CACHE FILEPATH "Verified first-parent object launcher for hosted sanitizer products")
if(BUSTER_CI_OBJECT_LAUNCHER)
    set(CMAKE_C_COMPILER_LAUNCHER "${BUSTER_CI_OBJECT_LAUNCHER}")
endif()
set(BUSTER_RELEASE_PARTS 0 CACHE STRING "1 builds Release's main.c units in parts before the optimizer, as Develop's (a -parts tree)")
set(BUSTER_SHIFT_SOURCE "" CACHE STRING "The source whose code the shifted links move (build.sh shifts)")
set(BUSTER_SHIFTS "" CACHE STRING "The shifted links' padding sizes in bytes (build.sh shifts)")

include(cmake/BusterSettings.cmake)
buster_settings_normalize()
buster_settings_tools("${CMAKE_C_COMPILER}")
buster_settings_linker()
# The start's code order (#1444, cmake/BusterStartOrder.cmake): in a static link, whatever the linker, so that switching
# it relinks alone, every unit's functions in sections of their own; and with lld or buster-ld (#5848), the functions
# the commands run at their start (cmake/BusterStartOrder.txt) placed together before .text.
#
# The executable's pages in huge pages (#2873, docs/commands/build.md): a static link places each segment as far from
# its bytes in the file as a multiple of 2 MB (-z max-page-size), which is what lets the kernel map a 2 MB range of the
# file that the page cache holds as one huge page by one fault, where main's text was a page off. The segments' sizes
# and contents are the same; the addresses between them skip to the next 2 MB.
set(buster_start_order FALSE)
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
message(STATUS "buster: variant ${buster_variant}, stage 1 linker: ${buster_linker}, static: ${buster_static}, start order: ${buster_start_order}")

find_program(BUSTER_NM NAMES nm llvm-nm NO_CACHE REQUIRED)

# The toolchain's identity, as build.sh records it, for build.sh to see when a tree a preset configured has another
# clang now: CMake itself notices a compiler at another path, but not another file or version at the same one (after
# which `cmake --fresh --preset NAME` configures the tree afresh).
get_filename_component(compiler_file "${CMAKE_C_COMPILER}" REALPATH)
execute_process(COMMAND "${CMAKE_C_COMPILER}" --version OUTPUT_VARIABLE compiler_version)
string(REGEX MATCH "^[^\n]*" compiler_version "${compiler_version}")
file(WRITE "${CMAKE_BINARY_DIR}/buster-toolchain.txt" "clang ${CMAKE_C_COMPILER} (${compiler_file}): ${compiler_version}\n")

# The flags' only differences from a direct clang command are the build's mechanics: CMake's depfile options and
# CMAKE_INTDIR, a definition no source reads, the include directory's absolute path, and -fmacro-prefix-map, which
# keeps __FILE__ relative to the source directory, as it is when clang runs from there (assert's messages).
# Nor does the link take CMake's additions: no RPATH for the baseline runtime's libraries, which the executable has
# never had, and no linker depfile (--dependency-file), which CMake probes on the default linker rather than the one
# BUSTER_LINKER selects. The link's inputs are the objects and the files given by path, which CMake tracks itself.
set(CMAKE_SKIP_RPATH ON)
set(CMAKE_LINK_DEPENDS_USE_LINKER OFF)

# Arguments in one SHELL: group, which keeps them in their order and as many times as they come; CMake would otherwise
# merge repeated options.
function(buster_shell_group output)
    set(group "")
    foreach(argument IN LISTS ARGN)
        string(REPLACE "\\" "\\\\" argument "${argument}")
        string(REPLACE "\"" "\\\"" argument "${argument}")
        string(APPEND group " \"${argument}\"")
    endforeach()
    if(group STREQUAL "")
        set(${output} "" PARENT_SCOPE)
    else()
        set(${output} "SHELL:${group}" PARENT_SCOPE)
    endif()
endfunction()

set(flags ${buster_flags})
list(TRANSFORM flags REPLACE "^-Isrc$" "-I${CMAKE_SOURCE_DIR}/src")
set(cmake_flags ${flags})
# Ordinary CMake targets receive these once through CMAKE_* above; custom compiler commands use flags in full.
if(buster_sysroot_flags)
    list(REMOVE_ITEM cmake_flags ${buster_sysroot_flags})
endif()
buster_shell_group(flags_group ${cmake_flags})
buster_shell_group(defines_group ${buster_defines})

# The compile options of a unit of the executable: the Release configuration's debug information and optimization
# (BusterSettings.cmake), the Debug configuration's or the Develop configuration's (Release's optimization with line
# tables), around the flags, then the definitions, as print-compile-flags prints them.
buster_shell_group(develop_debug_group ${BUSTER_DEVELOP_CONFIGURATION_DEBUG} ${BUSTER_LINE_TABLES_CODEGEN})
# The configurations whose debug information is line tables alone take BUSTER_LINE_TABLES_CODEGEN
# (BusterSettings.cmake): Develop always, and Release in a sanitizer build; buster_release_line_tables is Release's,
# for its parts' jobs too.
set(buster_release_line_tables "")
if(buster_debug STREQUAL "-gline-tables-only")
    set(buster_release_line_tables ${BUSTER_LINE_TABLES_CODEGEN})
endif()
buster_shell_group(release_debug_group ${buster_debug} ${buster_release_line_tables})
# Optional Clang diagnostics for the edit loop. Apply them to the custom IR
# compiles as well as CMake's normal C compiles, including Develop's parts.
set(BUSTER_CLANG_TIMING off CACHE STRING "Clang timing diagnostics: off, trace, report or both")
set(clang_timing_flags "")
if(BUSTER_CLANG_TIMING MATCHES "^(trace|both)$")
    list(APPEND clang_timing_flags -ftime-trace -ftime-trace-verbose)
endif()
if(BUSTER_CLANG_TIMING MATCHES "^(report|both)$")
    list(APPEND clang_timing_flags -ftime-report)
endif()
function(buster_unit_options target definitions)
    target_compile_options(${target} PRIVATE ${clang_timing_flags}
        "$<$<CONFIG:Release>:${release_debug_group}>"
        "$<$<CONFIG:Debug>:${BUSTER_DEBUG_CONFIGURATION_DEBUG}>"
        "$<$<CONFIG:Develop>:${develop_debug_group}>"
        "${flags_group}"
        "$<IF:$<CONFIG:Debug>,${BUSTER_DEBUG_CONFIGURATION_OPTIMIZATION},${buster_optimization}>"
        ${definitions}
        "-fmacro-prefix-map=${CMAKE_SOURCE_DIR}/=")
endfunction()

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
# The link of `target`, an executable of objects: fixed-address (-no-pie) but for TSan's and MSan's PIEs, by the
# selected linker. As a PIE, its 10.6 MB of pointer tables (.data.rel.ro) took 366,684 relative relocations at every
# start, whose 2,800 page faults made a run that does nothing take 8 to 13 ms, where linked at its address it takes
# 1.5 ms with 113 (#86: link-foreign and the tests run it as a process of its own, and a small link's work is 0.8 ms).
# The link's arguments before the objects and after them: into `before` and `after`. libm is a needed library only where the link references it (#652): the compiler's own
# floating operations are host_math.h's and its tests' libm calls go through dlopen (test_libm.c), so that a compile
# doesn't load libm.so.6 at its start, 24 microseconds and 12 page faults on the 9700X; a build whose code still calls
# libm (a fuzzing runtime) takes it.
function(buster_link_arguments before after)
    set(options ${buster_sysroot_flags} ${buster_link_mode} ${buster_sanitizer_flags} ${buster_linker_flags})
    set(${before} ${options} PARENT_SCOPE)
    set(${after} ${buster_fuzz_libraries} -Wl,--push-state,--as-needed -lm -Wl,--pop-state -ldl PARENT_SCOPE)
endfunction()
function(buster_link target)
    if(ARGC GREATER 1)
        set(start_order_script "${ARGV1}")
    endif()
    set_target_properties(${target} PROPERTIES LINKER_LANGUAGE C)
    buster_link_arguments(before after)
    if(buster_sysroot_flags)
        list(REMOVE_ITEM before ${buster_sysroot_flags})
    endif()
    target_link_options(${target} PRIVATE ${before})
    target_link_libraries(${target} PRIVATE ${after})
    if(buster_start_order)
        set_property(TARGET ${target} APPEND PROPERTY LINK_DEPENDS "${start_order_script}" "${start_order_symbols}")
    endif()
endfunction()

# The post-link step (build_step post-link) of `target`'s linked file into `output`: a copy, with the stack
# canary's absence checked in OBJECTS, the objects it links of the compiler's own code. ARGUMENTS go
# to the step, which also depends on DEPENDS.
function(buster_post_link target output)
    cmake_parse_arguments(PARSE_ARGV 2 post "" "" "ARGUMENTS;DEPENDS;OBJECTS")
    add_custom_command(OUTPUT "${output}"
        COMMAND "${BUSTER_BUILD_STEP}" post-link "INPUT=$<TARGET_FILE:${target}>" "OUTPUT=${output}"
            "NM=${BUSTER_NM}" "OBJECTS=${post_OBJECTS}" ${post_ARGUMENTS}
        DEPENDS ${target} "${BUSTER_BUILD_STEP}" ${post_DEPENDS}
        COMMENT "Checking ${target}'s executable"
        VERBATIM)
endfunction()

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
# Local Wavefront fixtures. Keep these out of all, the published compile database and the
# Release gate's directory. Ninja follows the unity includes and rebuilds just the edited side.
if(buster_sanitizer STREQUAL "none" AND NOT buster_fuzz)
    set(wf_flags_file "${CMAKE_SOURCE_DIR}/src/buster/app/drivers.flags")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${wf_flags_file}")
    function(wf_edit_driver name source)
        foreach(phase IN ITEMS compile link)
            file(STRINGS "${wf_flags_file}" line REGEX "^buster-${name} ${phase} ")
            list(LENGTH line count)
            if(NOT count EQUAL 1)
                message(FATAL_ERROR "Expected one buster-${name} ${phase} line in ${wf_flags_file}")
            endif()
            string(REGEX REPLACE "^buster-${name} ${phase} " "" line "${line}")
            separate_arguments(${phase} UNIX_COMMAND "${line}")
        endforeach()
        # Preserve repeated -mllvm options and override the optimization level last.
        buster_shell_group(options ${compile} -O0)
        add_executable(wf-edit-${name} EXCLUDE_FROM_ALL "${source}")
        set_target_properties(wf-edit-${name} PROPERTIES EXPORT_COMPILE_COMMANDS OFF)
        target_include_directories(wf-edit-${name} PRIVATE "${CMAKE_SOURCE_DIR}/src")
        target_compile_options(wf-edit-${name} PRIVATE ${buster_host_flags} "${options}" ${buster_defines})
        target_link_libraries(wf-edit-${name} PRIVATE ${link})
    endfunction()
    wf_edit_driver(cc src/buster/app/cc.c)
    wf_edit_driver(opt src/buster/app/opt.c)
    wf_edit_driver(wf src/tests/compiler/driver.c)
    wf_edit_driver(cxx src/buster/app/cxx.c)
    add_executable(wf-edit-gates EXCLUDE_FROM_ALL src/tests/compiler/gates.c)
    set_target_properties(wf-edit-gates PROPERTIES EXPORT_COMPILE_COMMANDS OFF)
    target_compile_options(wf-edit-gates PRIVATE -O0 -Wall -Wextra -Werror)
    add_custom_target(wf-edit
        COMMAND wf-edit-gates --fixture cond "$<TARGET_FILE:wf-edit-cc>" "${CMAKE_C_COMPILER}"
        WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
        VERBATIM)
endif()

add_executable(buster-ldc EXCLUDE_FROM_ALL src/buster/app/ldc.c)
target_include_directories(buster-ldc PRIVATE "${CMAKE_SOURCE_DIR}/src")
set_target_properties(buster-ldc PROPERTIES
    LINKER_LANGUAGE C
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/$<CONFIG>"
)
if(buster_sanitizer_flags)
    target_compile_definitions(buster-ldc PRIVATE BUSTER_LD_CLIENT_LIBC=1)
    target_compile_options(buster-ldc PRIVATE ${buster_sanitizer_flags} -Wall -Wextra -Werror)
    target_link_options(buster-ldc PRIVATE ${buster_sanitizer_flags})
else()
    target_compile_options(buster-ldc PRIVATE -Os -ffreestanding -fno-stack-protector -fno-asynchronous-unwind-tables -Wall -Wextra -Werror)
    target_link_options(buster-ldc PRIVATE -nostdlib -static -Wl,--build-id=none)
endif()

# own-linker: the executable and buster-ld linked again, from the same objects by the lines above, but by the tree's own
# buster-ld (#5848), into CONFIG/own/compiler and CONFIG/own/buster-ld. The correctness inventory runs their checks
# (src/buster/tools/ci/correctness.tests), so that a change of the linker that breaks buster's own link fails on the
# change. A static build's alone: the sanitizers' dynamic links are the toolchain's lines rather than the build's.
if(buster_static)
    # The settings' linker replaced, whose path and level are lld's or another's; what buster-ld needs said besides.
    function(buster_own_link target)
        cmake_parse_arguments(PARSE_ARGV 1 own "" "" "OPTIONS;LIBRARIES")
        list(FILTER own_OPTIONS EXCLUDE REGEX "^(--ld-path=.*|-Wl,-O0)$")
        set_target_properties(${target} PROPERTIES LINKER_LANGUAGE C RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/$<CONFIG>/own")
        target_link_options(${target} PRIVATE ${own_OPTIONS} "--ld-path=$<TARGET_FILE:buster-ld>")
        target_link_libraries(${target} PRIVATE ${own_LIBRARIES})
        set_property(TARGET ${target} APPEND PROPERTY LINK_DEPENDS "$<TARGET_FILE:buster-ld>")
        add_dependencies(${target} buster-ld)
    endfunction()
    buster_link_arguments(own_before own_after)
    add_executable(compiler_own EXCLUDE_FROM_ALL ${objects})
    set_target_properties(compiler_own PROPERTIES OUTPUT_NAME compiler)
    buster_own_link(compiler_own OPTIONS ${own_before} LIBRARIES ${own_after})
    add_executable(buster_ld_own EXCLUDE_FROM_ALL ${ld_objects})
    set_target_properties(buster_ld_own PROPERTIES OUTPUT_NAME buster-ld)
    buster_own_link(buster_ld_own OPTIONS ${buster_link_mode} ${buster_linker_flags} ${ld_start_order_options} -Wl,-e,buster_ld_entry -Wl,--startup-applies-irelative
        LIBRARIES -Wl,--push-state,--as-needed -lm -Wl,--pop-state -ldl)
    add_custom_target(own-linker DEPENDS compiler_own buster_ld_own)
endif()

# check-call-graph: each unit's LLVM IR, before any LLVM pass, at the Release configuration's optimization, with the
# flags but debug information and BUSTER_BUILD_DEFINES, and without sanitizer instrumentation, whose generated globals
# and runtime calls are not compiler state or source recursion (build_step call-graph). The IR is the same for
# both configurations; the check runs the configuration's executable on it.
set(call_graph "${CMAKE_BINARY_DIR}/call-graph")
set(captures "")
function(buster_capture source output)
    add_custom_command(OUTPUT "${output}"
        COMMAND "${CMAKE_C_COMPILER}" -S -emit-llvm ${buster_optimization} -Xclang -disable-llvm-passes ${flags} ${ARGN}
            "-fmacro-prefix-map=${CMAKE_SOURCE_DIR}/=" -fno-sanitize=all "${CMAKE_SOURCE_DIR}/${source}" -o "${output}"
            -MD -MF "${output}.d"
        DEPFILE "${output}.d"
        COMMENT "Capturing ${source}'s call graph"
        VERBATIM)
    set(captures ${captures} "${output}" PARENT_SCOPE)
endfunction()
buster_capture(src/samples/tools/dev/call-graph/inline.c "${call_graph}/capture/inline.ll")
buster_capture(src/samples/tools/dev/call-graph/strong.c "${call_graph}/capture/strong.ll")
# The files' own IR, which Develop's first step writes.
set(call_graph_units "")
foreach(file IN LISTS modules buster_tests ITEMS src/buster/app/main.c src/buster/app/tools.c src/buster/tools/dev/floors_benchmark.c src/buster/app/absent.c)
    string(REGEX REPLACE "^src/(.*)[.]c$" "\\1.ll" name "${file}")
    string(APPEND call_graph_units "${CMAKE_BINARY_DIR}/Develop/objects/${name}\n")
    list(APPEND captures "${CMAKE_BINARY_DIR}/Develop/objects/${name}")
endforeach()
file(CONFIGURE OUTPUT "${call_graph}/units.txt" CONTENT "${call_graph_units}" @ONLY)
# The wavefront engine's drivers & IR stack, each checked one at a time against the engine's own allowlist (#5365, #5522, #5523, #5524).
buster_capture(src/buster/app/cc.c "${call_graph}/wavefront/wf_cc.ll")
buster_capture(src/buster/app/opt.c "${call_graph}/wavefront/wf_opt_cc.ll")
buster_capture(src/tests/compiler/driver.c "${call_graph}/wavefront/wf_driver.ll")
buster_capture(src/tests/compiler/opt/opt.c "${call_graph}/wavefront/wf_opt_test.ll" -Wno-unused-function)
buster_capture(src/tests/compiler/opt/b1.c "${call_graph}/wavefront/wf_opt_b1_test.ll" -Wno-unused-function)
buster_capture(src/tests/compiler/opt/b2.c "${call_graph}/wavefront/wf_opt_b2_test.ll" -Wno-unused-function)
buster_capture(src/tests/compiler/opt/corpus.c "${call_graph}/wavefront/wf_opt_corpus_test.ll" -Wno-unused-function)
buster_capture(src/tests/compiler/opt/x86_64/enc.c "${call_graph}/wavefront/wf_opt_enc_test.ll" -Wno-unused-function)
buster_capture(src/tests/compiler/objcheck.c "${call_graph}/wavefront/wf_objcheck.ll" -Wno-unused-function)
buster_capture(src/tests/compiler/equiv.c "${call_graph}/wavefront/wf_equiv.ll" -Wno-unused-function)
buster_capture(src/tests/compiler/number.c "${call_graph}/wavefront/wf_number_test.ll" -Wno-unused-function)
buster_capture(src/buster/unity/buster_ld.c "${call_graph}/buster-ld/buster_ld.ll")
add_custom_target(call-graph-ir DEPENDS ${captures} "${BUSTER_BUILD_STEP}")
add_custom_target(check-call-graph
    COMMAND "${BUSTER_BUILD_STEP}" call-graph "COMPILER=${compiler}" "IR=${call_graph}"
    DEPENDS ${captures} "${compiler}" "${BUSTER_BUILD_STEP}"
    COMMENT "Checking the no-recursion rule on the call graph"
    VERBATIM USES_TERMINAL)
add_dependencies(check-call-graph compiler)

# Tests (CTest): `build` checks what the build made and needs nothing else; `correctness` runs the whole correctness
# inventory, src/buster/tools/ci/correctness.tests, through the configuration's executable's parallel runner, which
# gives each command that executable as BUSTER_COMPILER. The inventory needs CI's tools and frozen inputs (docs/ci.md),
# and its commands take every core, so it runs alone. Its commands' own ./build.sh calls (print-*, check-call-graph) get
# this tree's settings.
enable_testing()
set(settings_environment
    "BUSTER_HOST_ARCH=${BUSTER_HOST_ARCH}"
    "BUSTER_SYSROOT=${BUSTER_SYSROOT}"
    "BUSTER_GCC_TOOLCHAIN=${BUSTER_GCC_TOOLCHAIN}"
    "BUSTER_DEBUG_INFO=${BUSTER_DEBUG_INFO}"
    "BUSTER_LINKER=${BUSTER_LINKER}"
    "BUSTER_BUILD_DEFINES=${BUSTER_BUILD_DEFINES}"
    "BUSTER_SANITIZER=${BUSTER_SANITIZER}"
    "BUSTER_SANITIZER_OPTIMIZATION=${BUSTER_SANITIZER_OPTIMIZATION}"
    "BUSTER_FUZZ_AVAILABLE=${BUSTER_FUZZ_AVAILABLE}"
    "BUSTER_FUZZ_ENTRY=${BUSTER_FUZZ_ENTRY}"
    "BUSTER_OMIT_BENCHMARKS=${BUSTER_OMIT_BENCHMARKS}"
    "BUSTER_PARALLEL_CODEGEN=${BUSTER_PARALLEL_CODEGEN}")
add_test(NAME parallel-runner COMMAND "${compiler}" test-parallel)
set_tests_properties(parallel-runner PROPERTIES LABELS build)
add_test(NAME correctness COMMAND "${compiler}" parallel --timeout 600 "${CMAKE_SOURCE_DIR}/src/buster/tools/ci/correctness.tests"
    WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
set_tests_properties(correctness PROPERTIES LABELS correctness RUN_SERIAL TRUE TIMEOUT 21600
    ENVIRONMENT "${settings_environment}")
