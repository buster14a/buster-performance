# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
#
# The programs made of modules, and their two builds. A program's file in src/buster/unity/ includes all of its code. As one file it is compiled whole.
# In a modules build each .c file that it includes is an object of its own.

include_guard(GLOBAL)

# The .c files that a program's file includes, in their order.
function(buster_parts output unity)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/${unity}")
    file(STRINGS "${unity}" lines REGEX "^#include <[^>]*\\.c>$")
    list(TRANSFORM lines REPLACE "^#include <(.*)>$" "src/\\1")
    set(${output} "${lines}" PARENT_SCOPE)
endfunction()

# What a unit's compile adds in each configuration. Tests are never optimized. Without the calls' declarations (-gno-call-site-info) a line that a header
# gains leaves the IR of the files that only call its functions the same.
function(buster_unit_flags output test)
    set(optimization ${buster_optimization})
    if(test)
        set(optimization -O0)
    endif()
    set(${output} "$<$<CONFIG:Debug>:-g;-O0>" "$<$<CONFIG:Release>:${buster_debug};${buster_release_line_tables};${optimization}>"
        "$<$<CONFIG:Develop>:${BUSTER_DEVELOP_CONFIGURATION_DEBUG};${BUSTER_LINE_TABLES_CODEGEN};-gno-call-site-info;${optimization}>" PARENT_SCOPE)
endfunction()

# The precompiled system headers, for the code and for the tests: clang takes one only with the optimization that it was made with.
function(buster_precompile)
    foreach(kind IN ITEMS code test)
        string(COMPARE EQUAL ${kind} test test)
        buster_unit_flags(options ${test})
        set(pch "${CMAKE_BINARY_DIR}/$<CONFIG>/system-${kind}.pch")
        add_custom_command(OUTPUT "${pch}"
            COMMAND "${CMAKE_C_COMPILER}" ${flags} ${buster_defines} "${options}" -MD -MF "${pch}.d" -MT "${pch}" -x c-header "${CMAKE_SOURCE_DIR}/src/buster/system.h" -o "${pch}"
            DEPENDS "${CMAKE_SOURCE_DIR}/src/buster/system.h"
            DEPFILE "${pch}.d"
            COMMENT "Precompiling the system's headers (${kind})"
            COMMAND_EXPAND_LISTS
            VERBATIM)
    endforeach()
endfunction()

# The object of a file: from C in one command, but in Develop from C to unoptimized IR, and from there to the object. The second command runs only where the
# first one's result has changed (build_step ir). A program's file in src/buster/unity/ is always compiled whole, and has its system headers itself.
function(buster_object output source)
    cmake_parse_arguments(PARSE_ARGV 2 unit "TEST" "" "FLAGS")
    string(REGEX REPLACE "^src/(.*)\\.c$" "\\1" name "${source}")
    set(whole FALSE)
    if(source MATCHES "^src/buster/unity/")
        set(whole TRUE)
    endif()
    set(kind code)
    set(level ${buster_optimization})
    if(unit_TEST)
        set(kind test)
        set(level -O0)
    endif()
    buster_unit_flags(options ${unit_TEST})
    set(path "${CMAKE_SOURCE_DIR}/${source}")
    set(compile "${CMAKE_C_COMPILER}" ${flags} ${buster_defines} ${unit_FLAGS} "-fmacro-prefix-map=${CMAKE_SOURCE_DIR}/=")
    set(object "${CMAKE_BINARY_DIR}/$<CONFIG>/objects/${name}.c.o")
    set(pch "${CMAKE_BINARY_DIR}/$<CONFIG>/system-${kind}.pch")
    set(headers -include-pch "${pch}")
    if(whole)
        set(headers "")
        set(pch "")
    endif()
    add_custom_command(OUTPUT "${object}"
        COMMAND ${BUSTER_CI_OBJECT_LAUNCHER} ${compile} "${options}" ${headers} -MD -MF "${object}.d" -MT "${object}" -c "${path}" -o "${object}"
        DEPENDS "${path}" ${pch}
        DEPFILE "${object}.d"
        COMMENT "Compiling ${source}"
        COMMAND_EXPAND_LISTS
        VERBATIM)
    if(NOT whole)
        set(ir "${CMAKE_BINARY_DIR}/Develop/objects/${name}.ll")
        set(develop "${CMAKE_BINARY_DIR}/Develop/objects/${name}.ll.o")
        set(pch "${CMAKE_BINARY_DIR}/Develop/system-${kind}.pch")
        add_custom_command(OUTPUT "${ir}"
            COMMAND "${BUSTER_IR_STEP}" "${ir}" ${compile} ${BUSTER_DEVELOP_CONFIGURATION_DEBUG} ${BUSTER_LINE_TABLES_CODEGEN} -gno-call-site-info ${level} -include-pch "${pch}"
                -MD -MF "${ir}.d" -MT "${ir}" -Xclang -disable-llvm-passes -emit-llvm -S "${path}" -o -
            DEPENDS "${path}" "${pch}" "${BUSTER_IR_STEP}"
            DEPFILE "${ir}.d"
            COMMENT "Reading ${source}"
            VERBATIM)
        add_custom_command(OUTPUT "${develop}"
            COMMAND "${CMAKE_C_COMPILER}" -x ir ${buster_sysroot_flags} ${buster_host_flags} ${BUSTER_LINE_TABLES_CODEGEN} -fno-stack-protector ${level} -Wno-unused-command-line-argument
                -c "${ir}" -o "${develop}"
            DEPENDS "${ir}"
            COMMENT "Optimizing ${source}"
            VERBATIM)
        set(object "$<IF:$<CONFIG:Develop>,${develop},${object}>")
    endif()
    set(${output} "${object}" PARENT_SCOPE)
endfunction()

function(buster_objects output)
    cmake_parse_arguments(PARSE_ARGV 1 group "TEST" "" "FILES;FLAGS")
    set(kind "")
    if(group_TEST)
        set(kind TEST)
    endif()
    set(objects "")
    foreach(file IN LISTS group_FILES)
        buster_object(object ${file} ${kind} FLAGS ${group_FLAGS})
        list(APPEND objects "${object}")
    endforeach()
    set(${output} "${objects}" PARENT_SCOPE)
endfunction()

# The editor's database: each file with its command in the modules build, without the precompiled headers, so that it is right before the first build, and
# without tuning, which an older clangd may not know.
function(buster_editor_database)
    set(arguments "\"${CMAKE_C_COMPILER}\"")
    foreach(flag IN LISTS flags buster_defines)
        string(REPLACE "\\" "\\\\" flag "${flag}")
        string(REPLACE "\"" "\\\"" flag "${flag}")
        if(NOT flag MATCHES "^-mtune=")
            string(APPEND arguments ", \"${flag}\"")
        endif()
    endforeach()
    set(entries "")
    foreach(file IN LISTS ARGN)
        list(APPEND entries "  { \"directory\": \"${CMAKE_SOURCE_DIR}\", \"file\": \"${file}\", \"arguments\": [${arguments}, \"-c\", \"${file}\"] }")
    endforeach()
    string(REPLACE ";" ",\n" entries "${entries}")
    foreach(config IN LISTS CMAKE_CONFIGURATION_TYPES)
        file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/${config}/compile_commands.json" CONTENT "[\n${entries}\n]\n" @ONLY)
    endforeach()
endfunction()
