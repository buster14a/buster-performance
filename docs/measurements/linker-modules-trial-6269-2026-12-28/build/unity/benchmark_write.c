// The whole program as one file (docs/structure.md, "Build"). In a modules build each .c file here is an object of its own.
#pragma clang diagnostic ignored "-Wunused-function"
#pragma clang diagnostic ignored "-Wundefined-internal"
#include <buster/system.h>
#include <buster/linker/linker_system.h>
#include <buster/os.h>
#include <buster/linker/inflate.h>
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
#include <buster/linker/inflate_internal.h>
#include <buster/linker/zstd.h>
#include <buster/linker/link.h>
#include <buster/linker/link_internal.h>
#include <buster/linker/link_x86.h>
#include <buster/linker/import.h>
#include <buster/linker/import_internal.h>
#include <buster/linker/runtime.h>
#include <buster/linker/runtime_internal.h>
#include <buster/linker/runtime_paths.h>
#include <buster/linker/script.h>
#include <buster/linker/response.h>
#include <buster/linker/write.h>
#include <buster/linker/write_internal.h>
#include <buster/linker/options.h>
#include <buster/linker/order.h>
#include <buster/linker/resolve.h>
#include <buster/linker/resolve_internal.h>
#include <buster/linker/unwind.h>
#include <buster/linker/converted.h>
#include <buster/linker/debug.h>
#include <buster/linker/debug_internal.h>
#include <buster/linker/convert.h>
#include <buster/linker/convert_internal.h>
#include <buster/linker/literals.h>
#include <buster/linker/literals_internal.h>
#include <buster/linker/gc.h>
#include <buster/linker/gc_internal.h>
#include <buster/linker/icf.h>
#include <buster/linker/icf_internal.h>
#include <buster/linker/place.h>
#include <buster/linker/relink.h>
#include <buster/linker/driver.h>
#include <buster/linker/driver_internal.h>
#include <buster/linker/wire.h>
#include <buster/linker/daemon.h>
#include <buster/linker/daemon_internal.h>
#include <tests/linker/link_program.h>
#pragma clang attribute pop
#pragma clang attribute push(__attribute__((internal_linkage)), apply_to = function)
#include <buster/arena_state.c>
#include <buster/lane_state.c>
#include <buster/arena.c>
#include <buster/lane.c>
#include <buster/exit_helper.c>
#include <buster/linker/link.c>
#include <buster/linker/import.c>
#include <buster/linker/runtime.c>
#include <buster/linker/script.c>
#include <buster/linker/write.c>
#include <buster/linker/write_impl.c>
#pragma clang attribute pop
#include <buster/linker/inflate.c>
#pragma clang attribute push(__attribute__((internal_linkage)), apply_to = function)
#include <tests/linker/link_program.c>
#pragma clang attribute pop
#include <buster/tools/dev/write_benchmark.c>
