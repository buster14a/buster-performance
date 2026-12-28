// The whole program as one file (docs/structure.md, "Build"). In a modules build each .c file here is an object of its own.
#pragma clang diagnostic ignored "-Wunused-function"
#pragma clang diagnostic ignored "-Wundefined-internal"
#include <buster/system.h>
#include <buster/linker/linker_system.h>
#include <buster/os.h>
#pragma clang attribute push(__attribute__((internal_linkage)), apply_to = any(function, variable(is_global)))
#include <buster/base.h>
#include <buster/string.h>
#include <buster/cpu.h>
#include <buster/arena.h>
#include <buster/arena_internal.h>
#include <buster/lane.h>
#include <buster/lane_internal.h>
#include <buster/exit_helper.h>
#include <buster/exit_helper_internal.h>
#pragma clang attribute pop
#pragma clang attribute push(__attribute__((internal_linkage)), apply_to = function)
#include <buster/arena_state.c>
#include <buster/lane_state.c>
#include <buster/arena.c>
#include <buster/lane.c>
#include <buster/exit_helper.c>
#pragma clang attribute pop
#include <buster/tools/dev/lane_benchmark.c>
