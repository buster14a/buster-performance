# What each module offers

Every name of a module that another module uses, as `modules offers` prints it, on the tree of README.md. Names of one kind and one
file with the same users in the same programs share an entry: the file where they stand today, the modules that use them, and the
programs in which some module does.

Programs: cc is buster-wf-cc, opt is buster-wf-opt, cxx is buster-wf-cxx, ld is buster-ld, ldc is buster-ldc, wf is buster-wf, dco is dco, b1-test is wf_opt_b1_test, b2-test is wf_opt_b2_test, enc-test is wf_opt_enc_test.

7106 names.

## base

5 macros.

### base: macros

- src/buster/base.h, used by cpu arena lane exit_helper link import runtime script write order resolve unwind debug convert gc relink number type
  intern pp unit preamble trace in cc opt cxx ld wf b1-test b2-test: `BUSTER_MAYBE_UNUSED`
- src/buster/base.h, used by cpu exit_helper write resolve relink driver engine type object pp lex lower capture b1 emit entry in cc opt cxx ld wf
  b1-test b2-test: `BUSTER_UNUSED`
- src/buster/base.h, used by link import write resolve unwind debug convert engine type numeral scan intern object encode pp lex lower preamble ir
  capture b1 b2 enc_wide cxx_names in cc opt cxx ld wf b1-test b2-test enc-test: `BUSTER_LIKELY`
- src/buster/base.h, used by os import resolve unwind debug convert engine type numeral scan intern object encode pp lex lower unit preamble ir
  capture b1 b2 enc enc_wide emit codegen opt cxx_text cxx_tape cxx_index entry in cc opt cxx ld wf b1-test b2-test enc-test: `BUSTER_UNLIKELY`
- lane.c, used by arena lane exit_helper driver entry in ld: `BUSTER_SANITIZER_RESOURCES`

## string

5 functions, 3 types, 6 fields, 3 macros.

### string: functions

- tools/performance/core.c, used by json in dco: `perf_buffer_byte`, `perf_buffer_bytes`, `perf_bytes_equal`, `perf_literal`
- tools/performance/core.c, used by file json in dco: `perf_buffer_append`

### string: types

- string8.h, used by link import runtime script write options resolve unwind converted debug convert gc place relink driver daemon in ld: `String8`
- tools/performance/core.c, used by json in dco: `PerfBuffer`
- tools/performance/core.c, used by sha256 file json in dco: `PerfBytes`

### string: fields

- string8.h, used by link import runtime script write options resolve unwind debug convert gc place relink driver daemon in ld: `String8.pointer`
- string8.h, used by link import runtime script write options resolve unwind debug convert literals gc place relink driver daemon in ld:
  `String8.length`
- tools/performance/core.c, used by json in dco: `PerfBuffer.data`, `PerfBuffer.size`
- tools/performance/core.c, used by sha256 file json in dco: `PerfBytes.data`, `PerfBytes.size`

### string: macros

- tools/performance/core.c, used by json in dco: `BUSTER_PERF_DEPTH_LIMIT`, `BUSTER_PERF_NODE_LIMIT`
- tools/performance/core.c, used by file in dco: `BUSTER_PERF_BYTE_LIMIT`

## cpu

3 functions, 1 type, 2 enumerators, 1 macro.

### cpu: functions

- host_tier.h, used by entry in ld: `host_tier_exit`, `host_tier_start`, `host_tier_unbuilt`

### cpu: types

- host_tier.h, used by entry in ld: `HostTier`

### cpu: enumerators

- host_tier.h, used by entry in ld: `HOST_TIER_V3`, `HOST_TIER_ZEN5`

### cpu: macros

- host_tier.h, used by entry in ld: `BUSTER_HOST_BASELINE`

## os

10 inline functions, 30 macros.

### os: inline functions

- c_wavefront_sys.h, used by entry in cc: `wf_sys_execve`, `wf_sys_exit`
- c_wavefront_sys.h, used by lex cxx_text in cc opt cxx wf b1-test: `wf_sys_mprotect`
- c_wavefront_sys.h, used by numeral pp cli opt_cli entry in cc opt cxx wf b1-test: `wf_str_put`
- c_wavefront_sys.h, used by object unit cli in cc opt cxx wf b1-test: `wf_sys_openat_raw`
- c_wavefront_sys.h, used by opt_cli entry in cc opt: `wf_sys_readlinkat`
- c_wavefront_sys.h, used by pp in cc opt cxx wf b1-test: `wf_str_u32`
- c_wavefront_sys.h, used by pp unit preamble cli entry in cc opt cxx wf b1-test: `wf_sys_read_raw`
- c_wavefront_sys.h, used by unit in cc opt cxx wf b1-test: `wf_sys_writev_raw`
- c_wavefront_sys.h, used by unit cxx_print cli in cc opt cxx wf b1-test: `wf_sys_write_raw`

### os: macros

- c_wavefront_sys.h, used by unit in cc opt cxx wf b1-test: `clock_gettime`, `pthread_create`, `pthread_join`
- c_wavefront_sys.h, used by object in cc opt cxx wf b1-test: `fstatfs`, `futimens`
- c_wavefront_sys.h, used by pp in cc opt cxx wf b1-test: `faccessat`, `time`
- c_wavefront_sys.h, used by engine intern object pp lex lower unit preamble ir capture b1 codegen cxx_tape entry in cc opt cxx wf b1-test: `madvise`
- c_wavefront_sys.h, used by engine intern object pp lower unit ir capture opt cli opt_cli in cc opt cxx wf b1-test: `munmap`
- c_wavefront_sys.h, used by engine type intern object pp lex lower unit preamble ir capture cxx_tape cli opt_cli in cc opt cxx wf b1-test: `mmap`
- c_wavefront_sys.h, used by entry in cc opt: `_exit`
- c_wavefront_sys.h, used by entry in cc opt cxx: `strtoul`
- c_wavefront_sys.h, used by lower in cc opt cxx wf b1-test: `getpid`
- c_wavefront_sys.h, used by numeral trace interp in cc opt cxx wf b1-test: `realloc`
- c_wavefront_sys.h, used by object cli opt_cli in cc opt cxx wf b1-test: `unlink`
- c_wavefront_sys.h, used by object pp lower unit preamble trace cli opt_cli entry in cc opt cxx wf b1-test: `close`
- c_wavefront_sys.h, used by object pp lower unit trace cli opt_cli entry in cc opt cxx wf b1-test: `open`
- c_wavefront_sys.h, used by object pp unit preamble cli opt_cli entry in cc opt cxx wf b1-test: `fstat`
- c_wavefront_sys.h, used by object unit cli opt_cli in cc opt cxx wf b1-test: `ftruncate`
- c_wavefront_sys.h, used by pp cxx_text in cc opt cxx wf b1-test: `localtime_r`
- c_wavefront_sys.h, used by pp cxx_text cli opt_cli in cc opt cxx wf b1-test: `stat`
- c_wavefront_sys.h, used by pp lower ir verify interp b2_verify b2_interp b1 codegen opt cxx_text opt_cli in cc opt cxx wf b1-test: `snprintf`
- c_wavefront_sys.h, used by pp lower unit cli in cc opt cxx wf b1-test: `syscall`
- c_wavefront_sys.h, used by pp trace interp b2_interp cxx_print in cc opt cxx wf b1-test: `malloc`
- c_wavefront_sys.h, used by pp unit cli in cc opt cxx wf b1-test: `openat`
- c_wavefront_sys.h, used by pp unit cxx_text in cc opt cxx wf b1-test: `access`
- c_wavefront_sys.h, used by pp unit trace interp b2_interp cxx_print in cc opt cxx wf b1-test: `free`
- c_wavefront_sys.h, used by preamble trace recognize b1 opt cli opt_cli entry in cc opt cxx wf b1-test: `fprintf`
- c_wavefront_sys.h, used by trace b2 in opt wf b1-test: `read`
- c_wavefront_sys.h, used by trace opt_cli in opt wf: `write`

## arena

12 functions, 2 types, 5 fields, 3 macros, 2 tables.

### arena: functions

- lane.c, used by entry in ld: `arena_limits_fix`, `arena_page_policy`
- lane.c, used by lane in ld: `arena_loadavg_runnable`, `arena_reserve_small`
- lane.c, used by convert in ld: `arena_rewind`
- lane.c, used by driver in ld: `arena_report_failure`
- lane.c, used by exit_helper in ld: `arena_warm_unlock`
- lane.c, used by lane link import write unwind debug convert literals gc place in ld: `arena_pop_to`
- lane.c, used by lane runtime resolve driver daemon in ld: `arena_release`
- lane.c, used by link import runtime script write options resolve debug convert literals gc driver daemon in ld: `arena_push`
- lane.c, used by link write debug in ld: `arena_push_array`
- lane.c, used by runtime resolve driver daemon in ld: `arena_reserve`

### arena: types

- lane.c, used by driver in ld: `ArenaFailure`
- lane.c, used by lane link import runtime script write options resolve unwind debug convert literals gc place relink driver daemon in ld: `Arena`

### arena: fields

- lane.c, used by daemon in ld: `Arena.peak`
- lane.c, used by driver in ld: `ArenaFailure.error`
- lane.c, used by lane link import runtime write unwind convert literals gc place in ld: `Arena.length`
- lane.c, used by lane runtime resolve debug convert gc driver daemon in ld: `Arena.base`
- lane.c, used by write convert in ld: `Arena.capacity`

### arena: macros

- lane.c, used by exit_helper in ld: `BUSTER_ARENA_HUGE_PAGE_BYTES`, `BUSTER_ARENA_PAGE_BYTES`
- lane.c, used by link import runtime write options resolve unwind debug convert literals gc place relink driver daemon in ld:
  `BUSTER_ARENA_PUSH_ARRAY`

### arena: tables

- lane.c, used by driver in ld: `arena_failure`
- lane.c, used by exit_helper in ld: `arena_executable_huge_pages`

## lane

26 functions, 5 types, 5 fields, 7 macros, 1 table.

### lane: functions

- lane.c, used by driver daemon in ld: `lane_flow_begin`, `lane_flow_end`, `lane_flow_lanes`, `lane_flow_next`, `lane_session_run`, `lane_widen`
- lane.c, used by driver in ld: `lane_alone`, `lane_restore`, `lane_session_asked`, `lane_session_current`, `lane_session_settle`
- lane.c, used by link write resolve debug convert literals driver daemon in ld: `lane_count`, `lane_index`, `lane_range`
- lane.c, used by link import write resolve unwind debug convert literals gc place daemon in ld: `scratch_begin`, `scratch_end`
- lane.c, used by resolve convert in ld: `lane_range_by_cost`, `lane_run`
- lane.c, used by resolve convert driver daemon in ld: `lane_flow_round_begin`, `lane_flow_round_end`
- lane.c, used by daemon in ld: `scratch_release`
- lane.c, used by exit_helper write in ld: `__rdtsc`
- lane.c, used by link write debug convert literals in ld: `lane_take`
- lane.c, used by link write resolve debug convert literals in ld: `lane_broadcast`
- lane.c, used by link write resolve debug convert literals driver in ld: `lane_sync`
- lane.c, used by write in ld: `lane_parts_by_cost`

### lane: types

- lane.c, used by driver in ld: `Lane`
- lane.c, used by driver daemon in ld: `LaneSession`
- lane.c, used by link import write resolve unwind debug convert literals gc place daemon in ld: `Scratch`
- lane.c, used by link write resolve debug convert literals driver daemon in ld: `Range64`
- lane.c, used by resolve convert driver daemon in ld: `LaneFlow`

### lane: fields

- lane.c, used by link write resolve debug convert literals driver daemon in ld: `Range64.begin`, `Range64.end`
- lane.c, used by exit_helper in ld: `LaneProcess.threads_created`
- lane.c, used by link import write resolve unwind debug convert literals gc place daemon in ld: `Scratch.arena`
- lane.c, used by write convert in ld: `Scratch.length`

### lane: macros

- lane.c, used by driver in ld: `BUSTER_LANE_SESSION_LAZY`, `BUSTER_LANE_SESSION_PARK_AT_END`
- lane.c, used by driver daemon in ld: `BUSTER_LANE_SESSION_PER_CORE`
- lane.c, used by exit_helper in ld: `BUSTER_START_DATA`
- lane.c, used by link resolve convert driver in ld: `BUSTER_LANE_MAX_COUNT`
- lane.c, used by write in ld: `BUSTER_LANE_PARTS_PER_LANE`
- lane.c, used by write daemon in ld: `BUSTER_LANE_CACHE_LINE_BYTES`

### lane: tables

- lane.c, used by exit_helper in ld: `lane_process`

## exit_helper

1 function.

### exit_helper: functions

- lane.c, used by entry in ld: `lane_exit_helper_start`

## inflate

1 function, 1 enumerator.

### inflate: functions

- inflate.c, used by import debug relink in ld: `inflate_zlib`

### inflate: enumerators

- inflate.h, used by import debug relink in ld: `INFLATE_ERROR_NONE`

## zstd

1 function, 1 enumerator.

### zstd: functions

- zstd_decompress.c, used by debug relink in ld: `zstd_decompress`

### zstd: enumerators

- zstd_decompress.c, used by debug relink in ld: `ZSTD_ERROR_NONE`

## link

45 functions, 4 inline functions, 10 types, 66 fields, 1 enumerator, 86 macros, 1 table.

### link: functions

- link.c, used by convert in ld: `link_add_name_borrowed_hashed`, `link_check_lanes`, `link_check_priorities`, `link_check_symbol`,
  `link_check_symbols_and_mark_special`, `link_define_symbol`, `link_groups_valid`, `link_hash_finish`, `link_initialize_deferred`, `link_rebase_ids`,
  `link_reserve_fixups`, `link_symbol_fits`, `link_symbol_flags_are_valid`
- link.c, used by import in ld: `link_add_name`, `link_hash_rows`, `link_hash_word_counts`, `link_priority_digits_valid`
- link.c, used by write in ld: `link_bound_suffix`, `link_c_identifier`, `link_priority_compare`, `link_symbol_elf_info`
- link.c, used by write convert in ld: `link_bound_suffix_bytes`, `link_class_is_written`, `link_section_index`, `link_section_slot`
- link.c, used by gc in ld: `link_check_fixups`, `link_class_is_array`, `link_initialize`
- link.c, used by convert gc in ld: `link_add_name_hashed`, `link_check`
- link.c, used by import gc in ld: `link_add_fixup`, `link_add_priority_digits`
- link.c, used by import resolve in ld: `link_hash_batch_rows`, `link_hash_finish_vector`
- link.c, used by import write convert gc in ld: `link_add_symbol`, `link_set_atom_section`
- link.c, used by import write convert gc place in ld: `link_add_atom`, `link_class_is_zero_fill`
- link.c, used by import convert in ld: `link_absolute_fits`
- link.c, used by import write convert in ld: `link_class_is_tls`
- link.c, used by import write resolve convert place driver in ld: `link_hash`
- link.c, used by place in ld: `link_reserve_atoms`
- link.c, used by resolve in ld: `link_hash_batch_rows2`
- link.c, used by runtime resolve place in ld: `link_hash_names`
- link.c, used by write literals gc relink in ld: `link_fixup_addend`

### link: inline functions

- link.c, used by convert in ld: `link_check_columns`, `link_check_fixup_range`
- link.c, used by import in ld: `link_hash_mix`
- link.c, used by import resolve in ld: `link_transpose_words`

### link: types

- link.c, used by convert in ld: `LinkCheckColumns`, `LinkError`
- link.c, used by converted convert gc in ld: `Link`
- link.c, used by import convert gc in ld: `LinkCapacity`
- link.c, used by import write convert gc place driver in ld: `NameId`
- link.c, used by import write convert literals gc relink driver daemon in ld: `FixupId`
- link.c, used by import write converted debug convert literals gc place relink driver daemon in ld: `SymbolId`
- link.c, used by import write gc in ld: `LinkPriorityRef`
- link.c, used by import write unwind converted convert literals gc place relink driver daemon in ld: `AtomId`
- link.c, used by write convert in ld: `LinkSectionIndex`

### link: fields

- link.c, used by import convert gc in ld: `LinkCapacity.atoms`, `LinkCapacity.fixups`, `LinkCapacity.names`, `LinkCapacity.priorities`,
  `LinkCapacity.symbols`, `LinkCapacity.wide_addends`, `LinkFixups.capacity`, `LinkFixups.wide_capacity`, `LinkFixups.wide_count`,
  `LinkNames.capacity`, `LinkSymbols.capacity`
- link.c, used by import write convert literals gc place relink driver daemon in ld: `Link.atoms`, `Link.symbols`, `LinkAtoms.class`,
  `LinkAtoms.count`, `LinkAtoms.size`, `LinkSymbols.atom`, `LinkSymbols.count`, `LinkSymbols.value`
- link.c, used by import write convert in ld: `Link.has_section_names`, `LinkAtoms.address`, `LinkFixupKind.width`, `LinkSymbols.got_slot`
- link.c, used by import write convert gc in ld: `Link.priorities`, `LinkAtoms.capacity`, `LinkPriorities.count`, `LinkSymbols.version`
- link.c, used by import write convert gc place relink driver in ld: `Link.names`, `LinkNames.bytes`, `LinkNames.length`, `LinkSymbols.name`
- link.c, used by import write convert literals gc relink driver daemon in ld: `Link.fixups`, `LinkAtoms.fixup_count`, `LinkFixups.target`,
  `LinkSymbols.flags`
- link.c, used by import gc in ld: `LinkPriorityRef.digits`, `LinkPriorityRef.flags`, `LinkPriorityRef.length`
- link.c, used by import write convert literals gc daemon in ld: `LinkFixups.addend`, `LinkFixups.kind`, `LinkFixups.wide_addends`
- link.c, used by import write convert literals gc driver in ld: `LinkAtoms.entsize`, `LinkAtoms.flags`, `LinkFixups.count`
- link.c, used by convert gc in ld: `Link.error`, `LinkPriorities.capacity`
- link.c, used by import write convert daemon in ld: `LinkSymbols.dynamic_index`, `LinkSymbols.reference`
- link.c, used by import write convert gc relink driver daemon in ld: `LinkAtoms.fixup_begin`, `LinkFixups.offset`
- link.c, used by import write convert literals gc relink driver in ld: `LinkAtoms.section`, `LinkAtoms.unit`
- link.c, used by write convert in ld: `Link.order_links`, `LinkSectionIndex.slots`
- link.c, used by write convert gc in ld: `LinkPriorities.atom`, `LinkPriorities.priority`
- link.c, used by import convert in ld: `Link.name_arena`
- link.c, used by import write convert gc driver in ld: `LinkNames.count`
- link.c, used by import write convert gc place in ld: `LinkNames.hash`
- link.c, used by import write convert gc place relink driver daemon in ld: `LinkSymbols.source`
- link.c, used by import write convert literals gc in ld: `LinkAtoms.type`
- link.c, used by import write convert literals gc place relink driver in ld: `LinkAtoms.alignment_log2`
- link.c, used by import write convert literals gc relink in ld: `LinkAtoms.bytes`
- link.c, used by import write convert literals gc relink daemon in ld: `LinkSymbols.size`
- link.c, used by import write convert relink in ld: `LinkFixups.elf_type`
- link.c, used by write in ld: `LinkFixupKind.pc_relative`

### link: enumerators

- link.c, used by convert gc in ld: `LINK_ERROR_NONE`

### link: macros

- link.c, used by import write in ld: `BUSTER_LINK_FIXUP_DTPOFF32`, `BUSTER_LINK_FIXUP_DTPOFF64`, `BUSTER_LINK_FIXUP_GOT32`,
  `BUSTER_LINK_FIXUP_GOT64`, `BUSTER_LINK_FIXUP_GOTPC32`, `BUSTER_LINK_FIXUP_GOTPC64`, `BUSTER_LINK_FIXUP_GOTTPOFF`, `BUSTER_LINK_FIXUP_SIZE32`,
  `BUSTER_LINK_FIXUP_SIZE64`, `BUSTER_LINK_FIXUP_TPOFF32`, `BUSTER_LINK_FIXUP_TPOFF64`
- link.c, used by import write daemon in ld: `BUSTER_LINK_FIXUP_CALL_GOT`, `BUSTER_LINK_FIXUP_GOTPC32_TLSDESC`, `BUSTER_LINK_FIXUP_GOTPCREL`,
  `BUSTER_LINK_FIXUP_LOAD_GOT`, `BUSTER_LINK_FIXUP_NONE`, `BUSTER_LINK_FIXUP_PLTOFF64`, `BUSTER_LINK_FIXUP_TLSDESC_CALL`, `BUSTER_LINK_FIXUP_TLSGD`,
  `BUSTER_LINK_FIXUP_TLSLD`
- link.c, used by import write convert literals daemon in ld: `BUSTER_LINK_FIXUP_ABS32`, `BUSTER_LINK_FIXUP_ABS32S`, `BUSTER_LINK_FIXUP_ABS64`,
  `BUSTER_LINK_FIXUP_CALL`, `BUSTER_LINK_FIXUP_PC32`, `BUSTER_LINK_SYMBOL_TYPE`
- link.c, used by import write literals in ld: `BUSTER_LINK_FIXUP_ABS16`, `BUSTER_LINK_FIXUP_ABS8`, `BUSTER_LINK_FIXUP_GOTOFF32`,
  `BUSTER_LINK_FIXUP_GOTOFF64`, `BUSTER_LINK_FIXUP_PC16`, `BUSTER_LINK_FIXUP_PC8`
- link.c, used by write convert in ld: `BUSTER_LINK_SOURCE_LINKER`, `BUSTER_LINK_SYMBOL_GLOBAL`, `BUSTER_LINK_SYMBOL_IFUNC`,
  `BUSTER_LINK_SYMBOL_NOTYPE`, `BUSTER_LINK_SYMBOL_PROTECTED`
- link.c, used by import write convert in ld: `BUSTER_LINK_SOURCE_RUNTIME_SHARED`, `BUSTER_LINK_SYMBOL_FUNCTION`, `BUSTER_LINK_SYMBOL_TLS`
- link.c, used by import write gc place driver in ld: `BUSTER_LINK_CLASS_FINI_ARRAY`, `BUSTER_LINK_CLASS_INIT_ARRAY`,
  `BUSTER_LINK_CLASS_PREINIT_ARRAY`
- link.c, used by convert in ld: `BUSTER_LINK_SYMBOL_OBJECT`, `BUSTER_LINK_SYMBOL_UNIQUE`
- link.c, used by import in ld: `BUSTER_LINK_FIXUP_KINDS`, `BUSTER_LINK_SYMBOL_COMMON`
- link.c, used by import resolve in ld: `BUSTER_LINK_HASH_MULTIPLIER`, `BUSTER_LINK_HASH_SEED`
- link.c, used by import write convert driver in ld: `BUSTER_LINK_CLASS_DATA_RELRO`, `BUSTER_LINK_CLASS_TBSS`
- link.c, used by import write convert gc driver in ld: `BUSTER_LINK_CLASS_FINI`, `BUSTER_LINK_CLASS_INIT`
- link.c, used by import write convert literals gc daemon in ld: `BUSTER_LINK_FIXUP_KIND`, `BUSTER_LINK_FIXUP_WIDE`
- link.c, used by import write convert place driver in ld: `BUSTER_LINK_CLASS_DATA`, `BUSTER_LINK_CLASS_TEXT`
- link.c, used by import write convert relink driver in ld: `BUSTER_LINK_SOURCE_ABSOLUTE`, `BUSTER_LINK_SYMBOL_LOCAL`
- link.c, used by write convert gc in ld: `BUSTER_LINK_SYMBOL_DEFAULT`, `BUSTER_LINK_SYMBOL_WEAK`
- link.c, used by write relink in ld: `BUSTER_LINK_SYMBOL_INFO`, `BUSTER_LINK_SYMBOL_INTERNAL`
- link.c, used by import convert in ld: `BUSTER_LINK_SOURCE_COUNT`
- link.c, used by import gc in ld: `BUSTER_LINK_PRIORITY_COMPLEMENT`
- link.c, used by import literals daemon in ld: `BUSTER_LINK_SYMBOL_SECTION`
- link.c, used by import write convert daemon in ld: `BUSTER_LINK_SOURCE_FOREIGN_SHARED`
- link.c, used by import write convert gc driver daemon in ld: `BUSTER_LINK_CLASS_EH_FRAME`
- link.c, used by import write convert gc place in ld: `BUSTER_LINK_CLASS_NONE`
- link.c, used by import write convert gc relink in ld: `BUSTER_LINK_SOURCE_NONE`
- link.c, used by import write convert literals in ld: `BUSTER_LINK_FIXUP_PC64`
- link.c, used by import write convert literals gc driver in ld: `BUSTER_LINK_CLASS_RODATA`
- link.c, used by import write convert place relink driver in ld: `BUSTER_LINK_CLASS_BSS`
- link.c, used by import write convert relink in ld: `BUSTER_LINK_SYMBOL_VISIBILITY_SHIFT`
- link.c, used by import write driver in ld: `BUSTER_LINK_CLASS_TDATA`
- link.c, used by import write literals driver in ld: `BUSTER_LINK_CLASS_STRINGS`
- link.c, used by import write resolve convert in ld: `BUSTER_LINK_MAX_ALIGNMENT_LOG2`
- link.c, used by runtime write options resolve convert driver in ld: `BUSTER_ARRAY_LENGTH`
- link.c, used by write convert gc relink in ld: `BUSTER_LINK_SYMBOL_VISIBILITY`
- link.c, used by write convert gc relink driver in ld: `BUSTER_LINK_SYMBOL_BINDING`
- link.c, used by write convert literals in ld: `BUSTER_LINK_UNIT_SHARED`
- link.c, used by write convert place in ld: `BUSTER_LINK_SOURCE_FOREIGN_OBJECT`
- link.c, used by write convert relink in ld: `BUSTER_LINK_SYMBOL_HIDDEN`
- link.c, used by write debug literals in ld: `BUSTER_INLINE`
- link.c, used by write driver in ld: `BUSTER_LINK_CLASS_EXCEPT_TABLE`
- link.c, used by write gc driver in ld: `BUSTER_LINK_CLASS_COUNT`

### link: tables

- link.c, used by import write convert in ld: `link_fixup_kinds`

## import

56 functions, 10 inline functions, 24 types, 154 fields, 20 enumerators, 9 macros, 1 table.

### import: functions

- import.c, used by resolve in ld: `import_archive`, `import_archive_lazy`, `import_archive_member`, `import_archive_size`, `import_elf_header`,
  `import_elf_names`, `import_index_bucket`, `import_index_build`, `import_lane_mask`, `import_lanes_equal`, `import_lanes_have`, `import_library`,
  `import_library_find`, `import_match_names`, `import_name_matches`, `import_object_groups`, `import_store16`, `import_store32`,
  `import_store32_batch`, `import_store8`, `import_strings_end`, `import_vector_groups_cached`, `import_vector_symbol_sections`,
  `import_vector_symbol_table`
- import.c, used by convert in ld: `import_kind_table`, `import_load_records3_words12`, `import_mark`, `import_object_symbols`,
  `import_relocation_entries`, `import_relocations`, `import_sections`, `import_store64`, `import_symbol_flags`, `import_vector_sections`,
  `import_vector_sections_mode`, `import_vector_symbols_mode`
- import.c, used by daemon in ld: `import_fixup_kind`, `import_got_kind`
- import.c, used by runtime resolve in ld: `import_name_length`, `import_script`
- import.c, used by runtime resolve daemon in ld: `import_elf`, `import_table`
- import.c, used by convert driver in ld: `import_section_family`
- import.c, used by resolve convert in ld: `import_load_records3`
- import.c, used by resolve daemon in ld: `import_symbols`
- import.c, used by resolve unwind debug convert daemon in ld: `import_symbol_section`
- import.c, used by resolve unwind debug convert gc relink driver daemon in ld: `import_symbol`
- import.c, used by runtime in ld: `import_library_symbols`
- import.c, used by runtime convert in ld: `import_equal`
- import.c, used by runtime debug convert gc relink driver daemon in ld: `import_section_bytes`
- import.c, used by runtime resolve convert in ld: `import_within`
- import.c, used by runtime resolve convert driver daemon in ld: `import_string`
- import.c, used by runtime resolve convert place relink driver daemon in ld: `import_section_name`
- import.c, used by runtime resolve debug convert in ld: `import_fail`
- import.c, used by runtime resolve debug convert gc place relink driver daemon in ld: `import_section_header`
- import.c, used by write unwind relink daemon in ld: `import_sort_relocations`

### import: inline functions

- import.c, used by convert in ld: `import_fixup_check_for_object`, `import_fixup_pass_begin`, `import_fixup_pass_end`, `import_fixup_pass_entries`,
  `import_fixup_pass_relocations`, `import_fixup_pass_resume`, `import_library_lookup`, `import_vector_fixups`
- import.c, used by resolve in ld: `import_same_bytes`, `import_section_name_rows_batch`

### import: types

- import.c, used by resolve in ld: `ImportArchive`, `ImportArchiveIndex`, `ImportArchiveSymbol`, `ImportGroupGlobalCache`, `ImportLibrary`,
  `ImportMember`, `ImportNameIndex`, `ImportNameMatches`, `ImportScriptAssignment`, `ImportVectorSections`
- import.c, used by convert in ld: `ImportFixupCheck`, `ImportFixupColumns`, `ImportFixupObjSpecial`, `ImportFixupPass`, `ImportMark`,
  `ImportVectorFixups`
- import.c, used by runtime in ld: `ImportDynamicSymbols`, `ImportLibrarySections`
- import.c, used by resolve convert daemon in ld: `ImportSymbols`
- import.c, used by resolve convert gc in ld: `ImportObject`
- import.c, used by resolve debug in ld: `ImportError`
- import.c, used by runtime resolve in ld: `ImportScript`
- import.c, used by runtime resolve converted convert daemon in ld: `ImportResult`
- import.c, used by runtime resolve daemon in ld: `ImportElf`

### import: fields

- import.c, used by convert in ld: `ImportExports.count`, `ImportExports.flags`, `ImportExports.hash`, `ImportExports.section`, `ImportExports.size`,
  `ImportExports.value`, `ImportFixupCheck.atomic_copied`, `ImportFixupCheck.copied`, `ImportFixupCheck.max_global_special`,
  `ImportFixupCheck.max_local_special`, `ImportFixupCheck.max_special_sym`, `ImportFixupCheck.min_global_special`,
  `ImportFixupCheck.min_local_special`, `ImportFixupCheck.min_special_sym`, `ImportFixupCheck.obj_special_count`,
  `ImportFixupCheck.obj_special_scanned`, `ImportFixupCheck.obj_special_shared_func`, `ImportFixupCheck.obj_special_sym`,
  `ImportFixupCheck.shared_func_bits`, `ImportFixupCheck.special_bits`, `ImportFixupCheck.sym_flags`, `ImportFixupCheck.sym_source`,
  `ImportFixupColumns.addend`, `ImportFixupColumns.elf_type`, `ImportFixupColumns.kind`, `ImportFixupColumns.offset`, `ImportFixupColumns.target`,
  `ImportFixupColumns.wide_addends`, `ImportFixupColumns.wide_base`, `ImportFixupObjSpecial.count`, `ImportFixupObjSpecial.shared_func`,
  `ImportFixupObjSpecial.sym`, `ImportFixupPass.all_checked`, `ImportFixupPass.check`, `ImportFixupPass.unit`, `ImportMark.arena`, `ImportMark.atoms`,
  `ImportMark.fixups`, `ImportMark.name_bytes`, `ImportMark.names`, `ImportMark.priorities`, `ImportMark.symbols`, `ImportMark.wide_addends`,
  `ImportObject.executable_stack_section`, `ImportScriptAssignment.hidden`, `ImportScriptAssignment.name`, `ImportScriptAssignment.provide`,
  `ImportScriptAssignment.value`, `ImportVectorFixups.added`, `ImportVectorFixups.binding_failed`, `ImportVectorFixups.failed`,
  `ImportVectorFixups.missing`, `ImportVectorFixups.unordered`, `ImportVectorFixups.wide`
- import.c, used by resolve in ld: `ImportArchive.member_count`, `ImportArchive.members`, `ImportArchive.thin`, `ImportArchiveIndex.indexed`,
  `ImportArchiveIndex.member_count`, `ImportArchiveIndex.member_offsets`, `ImportArchiveIndex.members`, `ImportArchiveIndex.symbol_count`,
  `ImportArchiveIndex.symbols`, `ImportArchiveIndex.thin`, `ImportArchiveSymbol.member`, `ImportArchiveSymbol.name`, `ImportGroup.signature`,
  `ImportGroupGlobalCache.count`, `ImportGroupGlobalCache.first_global`, `ImportGroupGlobalCache.hashes`, `ImportGroupGlobalCache.lengths`,
  `ImportGroupGlobalCache.names`, `ImportLibrary.index`, `ImportLibrary.soname`, `ImportMember.bytes`, `ImportMember.nested`, `ImportMember.offset`,
  `ImportNameIndex.hash`, `ImportNameIndex.order`, `ImportObject.group_count`, `ImportObject.group_sections`, `ImportObject.groups`,
  `ImportReferences.weak`, `ImportScript.assignment_count`, `ImportScript.assignments`, `ImportScript.entry`, `ImportScript.include_count`,
  `ImportScript.includes`, `ImportScript.search_count`, `ImportScript.searches`, `ImportScript.undefined`, `ImportScript.undefined_count`,
  `ImportScript.version_global_count`, `ImportScript.version_globals`, `ImportScript.version_local_count`, `ImportScript.version_locals`,
  `ImportVectorSections.extended`, `ImportVectorSections.extended_count`, `ImportVectorSections.relocation_count`, `ImportVectorSections.relocations`,
  `ImportVectorSections.symbol_table_count`, `ImportVectorSections.symbol_tables`
- import.c, used by runtime in ld: `ImportDynamicSymbols.names`, `ImportHiddenExports.count`, `ImportHiddenExports.name`,
  `ImportHiddenExports.version`, `ImportLibrary.hidden`, `ImportLibrarySections.dynsym`, `ImportLibrarySections.versym`
- import.c, used by resolve convert in ld: `ImportExports.length`, `ImportExports.name`, `ImportExports.version`, `ImportLibrary.exports`,
  `ImportReferences.hash`, `ImportResult.symbol`
- import.c, used by runtime resolve in ld: `ImportReferences.version`, `ImportScript.input_count`, `ImportScript.inputs`,
  `ImportScriptInput.as_needed`, `ImportScriptInput.library`, `ImportScriptInput.name`
- import.c, used by runtime resolve convert in ld: `ImportLibrary.version_count`, `ImportLibrary.versions`, `ImportReferences.count`,
  `ImportVersion.index`, `ImportVersion.name`
- import.c, used by debug convert gc relink daemon in ld: `ImportObject.symbol_count`, `ImportObject.symbols`
- import.c, used by resolve convert daemon in ld: `ImportElf.bytes`, `ImportSymbols.section`
- import.c, used by resolve convert driver in ld: `ImportReferences.length`, `ImportReferences.name`
- import.c, used by resolve gc relink in ld: `ImportGroup.count`, `ImportGroup.first`
- import.c, used by runtime convert in ld: `ImportVersion.base`, `ImportVersion.hash`
- import.c, used by convert gc driver daemon in ld: `ImportObject.section_count`
- import.c, used by convert gc place relink driver daemon in ld: `ImportObject.section_atoms`
- import.c, used by debug convert in ld: `ImportResult.relocation`
- import.c, used by driver in ld: `ImportElf.is32`
- import.c, used by resolve convert gc driver in ld: `ImportResult.offset`
- import.c, used by resolve convert relink driver daemon in ld: `ImportSymbols.names`
- import.c, used by resolve debug convert in ld: `ImportResult.type`
- import.c, used by resolve debug convert daemon in ld: `ImportElf.section_offset`
- import.c, used by resolve debug relink daemon in ld: `ImportElf.section_names`
- import.c, used by resolve gc in ld: `ImportGroup.comdat`
- import.c, used by resolve place driver in ld: `ImportMember.name`
- import.c, used by resolve unwind daemon in ld: `ImportSymbols.extended`
- import.c, used by resolve unwind debug convert daemon in ld: `ImportSymbols.entries`
- import.c, used by resolve unwind debug convert relink driver daemon in ld: `ImportSymbols.count`
- import.c, used by runtime resolve convert driver in ld: `ImportLibrary.references`
- import.c, used by runtime resolve convert driver daemon in ld: `ImportResult.error`
- import.c, used by runtime resolve debug convert gc driver in ld: `ImportResult.section`
- import.c, used by runtime resolve debug convert place relink driver daemon in ld: `ImportElf.section_count`

### import: enumerators

- import.c, used by resolve in ld: `IMPORT_PATTERNS`, `IMPORT_PATTERN_CTORS_DOT`, `IMPORT_PATTERN_DOT`, `IMPORT_PATTERN_DTORS_DOT`,
  `IMPORT_PATTERN_EH_FRAME`, `IMPORT_PATTERN_FINI_ARRAY`, `IMPORT_PATTERN_GNU_STACK`, `IMPORT_PATTERN_INIT_ARRAY`, `IMPORT_PATTERN_NOTE`,
  `IMPORT_PATTERN_SFRAME`
- import.c, used by resolve convert in ld: `IMPORT_ERROR_MEMORY`, `IMPORT_PATTERN_CTORS`, `IMPORT_PATTERN_DTORS`
- import.c, used by driver in ld: `IMPORT_ERROR_ASSERTION`, `IMPORT_ERROR_UNSUPPORTED_SCRIPT`
- import.c, used by convert in ld: `IMPORT_ERROR_LINK`
- import.c, used by debug in ld: `IMPORT_ERROR_FORMAT`
- import.c, used by resolve debug convert driver in ld: `IMPORT_ERROR_UNSUPPORTED`
- import.c, used by runtime resolve debug in ld: `IMPORT_ERROR_BOUNDS`
- import.c, used by runtime resolve debug convert daemon in ld: `IMPORT_ERROR_NONE`

### import: macros

- import.c, used by resolve in ld: `BUSTER_IMPORT_ARCHIVE_HEADER_BYTES`, `BUSTER_IMPORT_ARCHIVE_MAGIC`, `BUSTER_IMPORT_PATTERN_BYTES`,
  `BUSTER_IMPORT_PATTERN_MASK`, `BUSTER_IMPORT_SHT_GNU_SFRAME`, `BUSTER_IMPORT_THIN_ARCHIVE_MAGIC`
- import.c, used by resolve convert in ld: `BUSTER_IMPORT_BATCH`, `BUSTER_IMPORT_LOW32`
- import.c, used by relink in ld: `BUSTER_IMPORT_SHT_LLVM_ADDRSIG`

### import: tables

- import.c, used by convert in ld: `import_section_patterns`

## runtime

11 functions, 4 types, 17 fields, 8 enumerators, 1 table.

### runtime: functions

- runtime.c, used by resolve in ld: `runtime_library_defines_version`, `runtime_library_dependencies`, `runtime_library_version_name`,
  `runtime_library_versions`
- runtime.c, used by convert in ld: `runtime_library_identity`, `runtime_linker_name`, `runtime_section`
- runtime.c, used by driver in ld: `runtime_discover_interpreter`, `runtime_release`
- runtime.c, used by convert driver in ld: `runtime_kind_is_static`
- runtime.c, used by convert driver daemon in ld: `runtime_kind_is_dynamic_executable`

### runtime: types

- runtime.c, used by resolve in ld: `RuntimeError`, `RuntimeLibraryVersions`
- runtime.c, used by convert driver in ld: `RuntimeKind`
- runtime.c, used by driver in ld: `Runtime`

### runtime: fields

- runtime.c, used by resolve in ld: `RuntimeHiddenExports.count`, `RuntimeHiddenExports.hash`, `RuntimeHiddenExports.length`,
  `RuntimeHiddenExports.name`, `RuntimeHiddenExports.version`, `RuntimeLibraryVersions.dependencies`, `RuntimeLibraryVersions.dependency_count`,
  `RuntimeLibraryVersions.hidden`, `RuntimeLibraryVersions.search_path`, `RuntimeVersionNeeds.count`, `RuntimeVersionNeeds.file`,
  `RuntimeVersionNeeds.hash`, `RuntimeVersionNeeds.weak`
- runtime.c, used by resolve driver in ld: `RuntimeLibraryVersions.needs`, `RuntimeLibraryVersions.reference_versions`, `RuntimeVersionNeeds.name`
- runtime.c, used by driver in ld: `Runtime.loader_path`

### runtime: enumerators

- runtime.c, used by convert driver in ld: `RUNTIME_KIND_DYNAMIC`, `RUNTIME_KIND_NO_PIE`, `RUNTIME_KIND_SHARED`, `RUNTIME_KIND_STATIC`,
  `RUNTIME_KIND_STATIC_PIE`
- runtime.c, used by convert in ld: `RUNTIME_OBJECT_START`
- runtime.c, used by resolve in ld: `RUNTIME_ERROR_MEMORY`
- runtime.c, used by resolve driver in ld: `RUNTIME_ERROR_NONE`

### runtime: tables

- runtime.c, used by convert in ld: `runtime_object_names`

## script

10 functions, 3 types, 71 fields, 25 macros.

### script: functions

- linker_script.c, used by driver in ld: `linker_script_ident_part`, `linker_script_ident_start`, `linker_script_names_files`, `linker_script_parse`
- linker_script.c, used by write convert in ld: `linker_script_defines`, `linker_script_matches_name`
- linker_script.c, used by write place in ld: `linker_script_apply`, `linker_script_name_is`
- linker_script.c, used by convert in ld: `linker_script_provides`
- linker_script.c, used by write place relink in ld: `linker_script_glob`

### script: types

- linker_script.c, used by write in ld: `LinkerScriptContent`, `LinkerScriptPattern`, `LinkerScriptSection`

### script: fields

- linker_script.c, used by write place in ld: `LinkerScriptContent.conditional`, `LinkerScriptContent.expr`, `LinkerScriptContent.name`,
  `LinkerScriptContent.plus`, `LinkerScriptExpr.a`, `LinkerScriptExpr.b`, `LinkerScriptExpr.kind`, `LinkerScriptExpr.name`, `LinkerScriptExpr.number`,
  `LinkerScriptExpr.op`, `LinkerScriptExpr.text`, `LinkerScriptSection.info`, `LinkerScriptSection.noload`, `LinkerScriptStmt.expr`,
  `LinkerScriptStmt.name`
- linker_script.c, used by write in ld: `LinkerScript.phdr_count`, `LinkerScript.phdrs`, `LinkerScriptContent.data_size`, `LinkerScriptExpr.c`,
  `LinkerScriptItem.conditional`, `LinkerScriptItem.expr`, `LinkerScriptItem.plus`, `LinkerScriptPhdr.flags`, `LinkerScriptPhdr.has_flags`,
  `LinkerScriptPhdr.name`, `LinkerScriptPhdr.type`, `LinkerScriptSection.phdrs`, `LinkerScriptStmt.conditional`, `LinkerScriptStmt.plus`
- linker_script.c, used by write place relink driver in ld: `LinkerScript.item_count`, `LinkerScript.items`, `LinkerScriptContent.kind`,
  `LinkerScriptContent.pattern_count`, `LinkerScriptContent.patterns`, `LinkerScriptItem.kind`, `LinkerScriptItem.stmt_count`,
  `LinkerScriptItem.stmts`, `LinkerScriptPattern.text`, `LinkerScriptSection.content_count`, `LinkerScriptSection.contents`,
  `LinkerScriptSection.name`, `LinkerScriptStmt.kind`, `LinkerScriptStmt.section`
- linker_script.c, used by driver in ld: `LinkerScript.elf32`, `LinkerScript.entry`, `LinkerScript.version_count`, `LinkerScript.version_nodes`,
  `LinkerScriptVersionNode.global_count`, `LinkerScriptVersionNode.globals`, `LinkerScriptVersionNode.local_count`, `LinkerScriptVersionNode.locals`,
  `LinkerScriptVersionNode.name`, `LinkerScriptVersionNode.parent`
- linker_script.c, used by write place driver in ld: `LinkerScriptItem.name`, `LinkerScriptPattern.sort`, `LinkerScriptSection.address`,
  `LinkerScriptSection.align`, `LinkerScriptSection.at`, `LinkerScriptSection.fill`, `LinkerScriptSection.phdr_count`
- linker_script.c, used by place in ld: `LinkerScriptContent.file`, `LinkerScriptContent.hidden`, `LinkerScriptContent.keep`, `LinkerScriptStmt.text`
- linker_script.c, used by convert in ld: `LinkerScript.hidden`, `LinkerScript.hidden_count`
- linker_script.c, used by write convert in ld: `LinkerScript.provided`, `LinkerScript.provided_count`
- linker_script.c, used by write convert driver in ld: `LinkerScript.defined`, `LinkerScript.defined_count`
- linker_script.c, used by place driver in ld: `LinkerScriptItem.after`

### script: macros

- linker_script.c, used by write in ld: `BUSTER_LINKER_SCRIPT_CONTENT_ASSERT`, `BUSTER_LINKER_SCRIPT_CONTENT_DATA`,
  `BUSTER_LINKER_SCRIPT_CONTENT_FILL`, `BUSTER_LINKER_SCRIPT_CONTENT_PROVIDE`, `BUSTER_LINKER_SCRIPT_EXPR_HEADERS`,
  `BUSTER_LINKER_SCRIPT_EXPR_SYMBOL`, `BUSTER_LINKER_SCRIPT_EXPR_TERNARY`, `BUSTER_LINKER_SCRIPT_EXPR_UNARY`, `BUSTER_LINKER_SCRIPT_ITEM_ASSERT`,
  `BUSTER_LINKER_SCRIPT_ITEM_ASSIGN`, `BUSTER_LINKER_SCRIPT_ITEM_PROVIDE`, `BUSTER_LINKER_SCRIPT_STMT_ASSIGN`, `BUSTER_LINKER_SCRIPT_STMT_PROVIDE`,
  `BUSTER_LINKER_SCRIPT_TOKEN_LAND`, `BUSTER_LINKER_SCRIPT_TOKEN_LOR`
- linker_script.c, used by write place in ld: `BUSTER_LINKER_SCRIPT_CONTENT_ASSIGN`, `BUSTER_LINKER_SCRIPT_EXPR_BINARY`,
  `BUSTER_LINKER_SCRIPT_EXPR_CALL`, `BUSTER_LINKER_SCRIPT_EXPR_DOT`, `BUSTER_LINKER_SCRIPT_EXPR_NUMBER`, `BUSTER_LINKER_SCRIPT_STMT_ASSERT`
- linker_script.c, used by write place relink driver in ld: `BUSTER_LINKER_SCRIPT_CONTENT_INPUT`, `BUSTER_LINKER_SCRIPT_STMT_SECTION`
- linker_script.c, used by place driver in ld: `BUSTER_LINKER_SCRIPT_ITEM_INSERTED`
- linker_script.c, used by write relink in ld: `BUSTER_LINKER_SCRIPT_ITEM_SECTIONS`

## response

2 functions, 1 table.

### response: functions

- main_response.c, used by daemon entry in ld: `main_response_expand`, `main_response_release`

### response: tables

- main_response.c, used by daemon entry in ld: `main_response_arguments`

## write

15 functions, 9 inline functions, 24 types, 201 fields, 35 enumerators, 29 macros.

### write: functions

- executable.c, used by unwind in ld: `executable_cie_indexable`
- executable.c, used by unwind daemon in ld: `executable_load32`
- executable_impl.c, used by daemon in ld: `executable_debug_apply_cursor`, `executable_debug_exact`, `executable_is_got_base`, `executable_is_ifunc`,
  `executable_is_refused`, `executable_kind_reads_got`, `executable_patch_range`
- executable_impl.c, used by place in ld: `executable_alignment_log2`, `executable_class_is_ordered`, `executable_sort_ranks`
- executable_impl.c, used by driver in ld: `executable_write`
- executable_impl.c, used by literals in ld: `executable_debug_string_place`
- executable_impl.c, used by place daemon in ld: `executable_align`

### write: inline functions

- executable.c, used by relink in ld: `executable_md5_begin`, `executable_md5_bytes`, `executable_md5_end`, `executable_sha1_begin`,
  `executable_sha1_bytes`, `executable_sha1_end`
- executable.c, used by daemon in ld: `executable_hash_begin`, `executable_hash_bytes`, `executable_hash_end`

### write: types

- executable.c, used by convert in ld: `ExecutableLibrary`, `ExecutableVersion`, `ExecutableVersionDef`
- executable.c, used by driver in ld: `ExecutableError`, `ExecutableOptions`, `ExecutableSymbols`
- executable.c, used by driver daemon in ld: `ExecutableCapture`, `ExecutableCause`, `ExecutableResult`
- executable.c, used by converted convert in ld: `ExecutableDynamic`, `ExecutableRuntime`
- executable.c, used by relink in ld: `ExecutableMd5`, `ExecutableSha1`
- executable.c, used by converted debug convert in ld: `ExecutableDebugSections`
- executable.c, used by daemon in ld: `ExecutableHash`
- executable.c, used by debug gc daemon in ld: `ExecutableDebugPart`
- executable.c, used by debug literals in ld: `ExecutableDebugStrings`
- executable.c, used by place in ld: `ExecutableInserted`
- executable.c, used by place driver in ld: `ExecutablePlacement`
- executable_impl.c, used by daemon in ld: `ExecutableDebugPatch`, `ExecutableLaneError`, `ExecutableLayout`, `ExecutablePatch`, `ExecutableShared`

### write: fields

- executable.c, used by driver in ld: `ExecutableDynamic.bind_now`, `ExecutableDynamic.flags_1`, `ExecutableDynamic.old_dtags`,
  `ExecutableDynamic.origin`, `ExecutableDynamic.runpath`, `ExecutableDynamic.soname`, `ExecutableOptions.atom_places`, `ExecutableOptions.build_id`,
  `ExecutableOptions.build_id_length`, `ExecutableOptions.build_id_style`, `ExecutableOptions.capture`, `ExecutableOptions.common_page_size`,
  `ExecutableOptions.debug_sections`, `ExecutableOptions.dynamic`, `ExecutableOptions.elf32`, `ExecutableOptions.emit_relocs`,
  `ExecutableOptions.entry`, `ExecutableOptions.executable_stack`, `ExecutableOptions.gnu_property`, `ExecutableOptions.has_image_base`,
  `ExecutableOptions.has_text_base`, `ExecutableOptions.hash_style`, `ExecutableOptions.image_base`, `ExecutableOptions.inserted_note_count`,
  `ExecutableOptions.inserted_notes`, `ExecutableOptions.link_order`, `ExecutableOptions.max_page_size`, `ExecutableOptions.names_nul_free`,
  `ExecutableOptions.no_eh_frame_hdr`, `ExecutableOptions.no_relro`, `ExecutableOptions.noseparate_code`, `ExecutableOptions.notext`,
  `ExecutableOptions.orphan_handling`, `ExecutableOptions.path`, `ExecutableOptions.placement`, `ExecutableOptions.pool_cies`,
  `ExecutableOptions.runtime`, `ExecutableOptions.script`, `ExecutableOptions.slot_sizes`, `ExecutableOptions.stack_size`, `ExecutableOptions.stage`,
  `ExecutableOptions.symbols`, `ExecutableOptions.text_base`, `ExecutableResult.atom`, `ExecutableResult.cause`, `ExecutableResult.error`,
  `ExecutableResult.fixup`, `ExecutableResult.limit`, `ExecutableResult.phase_times`, `ExecutableResult.start_time`, `ExecutableResult.symbol`,
  `ExecutableResult.system_error`, `ExecutableResult.value`, `ExecutableSymbols.count`, `ExecutableSymbols.ids`
- executable.c, used by daemon in ld: `ExecutableCapture.atom_file_offsets`, `ExecutableCapture.atom_padded_sizes`,
  `ExecutableCapture.build_id_digest_offset`, `ExecutableCapture.canonical_bits`, `ExecutableCapture.checked`, `ExecutableCapture.chunk_boundaries`,
  `ExecutableCapture.chunk_count`, `ExecutableCapture.chunk_hashes`, `ExecutableCapture.cie_begin`, `ExecutableCapture.cies`, `ExecutableCapture.crt`,
  `ExecutableCapture.debug_addresses`, `ExecutableCapture.dynamic_bits`, `ExecutableCapture.far_addresses`, `ExecutableCapture.file_size`,
  `ExecutableCapture.got_address`, `ExecutableCapture.got_slots`, `ExecutableCapture.has_build_id`, `ExecutableCapture.pie`,
  `ExecutableCapture.relaxable_bits`, `ExecutableCapture.relaxed_symbol`, `ExecutableCapture.scope_imports`, `ExecutableCapture.scope_static`,
  `ExecutableCapture.section_addresses`, `ExecutableCapture.section_count`, `ExecutableCapture.section_header_count`,
  `ExecutableCapture.section_headers_offset`, `ExecutableCapture.section_indices`, `ExecutableCapture.section_offsets`,
  `ExecutableCapture.section_sizes`, `ExecutableCapture.shstrtab_offset`, `ExecutableCapture.shstrtab_size`, `ExecutableCapture.stub_bits`,
  `ExecutableCapture.symbol_symtab_index`, `ExecutableCapture.symbolic_mode`, `ExecutableCapture.tls_block`, `ExecutableCapture.tlsgd_slots`,
  `ExecutableCapture.tlsld_slot`, `ExecutableCaptureCie.dropped`, `ExecutableCaptureCie.length`, `ExecutableCaptureCie.offset`,
  `ExecutableCaptureCie.place`
- executable.c, used by convert in ld: `ExecutableDynamic.export_versions`, `ExecutableDynamic.interpreter`, `ExecutableDynamic.libraries`,
  `ExecutableDynamic.library_count`, `ExecutableDynamic.note`, `ExecutableDynamic.position_dependent`, `ExecutableDynamic.relr`,
  `ExecutableDynamic.relr_version`, `ExecutableDynamic.symbolic`, `ExecutableDynamic.version_count`, `ExecutableDynamic.version_def_count`,
  `ExecutableDynamic.version_defs`, `ExecutableDynamic.versions`, `ExecutableLibrary.name`, `ExecutableLibrary.required`, `ExecutableRuntime.note`,
  `ExecutableVersion.hash`, `ExecutableVersion.index`, `ExecutableVersion.library`, `ExecutableVersion.name`, `ExecutableVersionDef.flags`,
  `ExecutableVersionDef.name`, `ExecutableVersionDef.parent`
- executable.c, used by convert gc in ld: `ExecutableDynamic.copies`, `ExecutableDynamic.copy_count`, `ExecutableDynamic.export_count`,
  `ExecutableDynamic.exports`, `ExecutableDynamic.fini`, `ExecutableDynamic.init`, `ExecutableDynamic.shared`, `ExecutableDynamic.tls_get_addr`,
  `ExecutableRuntime.tls_get_addr`
- executable.c, used by place in ld: `ExecutableInserted.alignment_log2`, `ExecutableInserted.name`, `ExecutableInserted.point`,
  `ExecutablePlacement.rank`, `ExecutablePlacement.section_count`, `ExecutablePlacement.section_of`, `ExecutablePlacement.sections`
- executable.c, used by debug daemon in ld: `ExecutableDebugPart.bytes`, `ExecutableDebugPart.offset`, `ExecutableDebugPart.relocation_count`,
  `ExecutableDebugPart.relocations`, `ExecutableDebugPart.size`
- executable.c, used by debug literals in ld: `ExecutableDebugSections.string_count`, `ExecutableDebugSections.strings`,
  `ExecutableDebugStrings.index`, `ExecutableDebugStrings.size`, `ExecutableDebugStrings.strings`
- executable.c, used by driver daemon in ld: `ExecutableCapture.arena`, `ExecutableCapture.atom_addresses`, `ExecutableCapture.atom_kept_sizes`,
  `ExecutableCapture.captured`, `ExecutableCapture.image_base`
- executable.c, used by debug literals gc daemon in ld: `ExecutableDebugPart.meanings`, `ExecutableDebugPart.owner`,
  `ExecutableDebugSections.part_begin`, `ExecutableDebugSections.parts`
- executable.c, used by literals in ld: `ExecutableDebugStrings.symbol`, `ExecutableDebugStrings.symbol_place`
- executable.c, used by debug in ld: `ExecutableDebugSections.alignments`
- executable.c, used by debug driver in ld: `ExecutableDebugSections.sizes`
- executable.c, used by debug gc daemon in ld: `ExecutableDebugPart.meaning_count`
- executable.c, used by debug literals daemon in ld: `ExecutableDebugStrings.compact_strings`
- executable_impl.c, used by daemon in ld: `ExecutableDebugPatch.addresses`, `ExecutableDebugPatch.debug`, `ExecutableDebugPatch.layout`,
  `ExecutableDebugPatch.link`, `ExecutableLaneError.error`, `ExecutableLayout.base`, `ExecutableLayout.crt`, `ExecutableLayout.pie`,
  `ExecutableLayout.section_index`, `ExecutableLayout.sections`, `ExecutablePatch.addends`, `ExecutablePatch.base`, `ExecutablePatch.canonical`,
  `ExecutablePatch.checked`, `ExecutablePatch.far_addresses`, `ExecutablePatch.got`, `ExecutablePatch.got_slots`, `ExecutablePatch.imports`,
  `ExecutablePatch.kinds`, `ExecutablePatch.offsets`, `ExecutablePatch.reference`, `ExecutablePatch.relaxable`, `ExecutablePatch.relaxed`,
  `ExecutablePatch.sizes`, `ExecutablePatch.targets`, `ExecutablePatch.tls_block`, `ExecutablePatch.tlsdesc_local`, `ExecutablePatch.tlsgd_slots`,
  `ExecutablePatch.tlsld_slot`, `ExecutablePatch.wide_addends`, `ExecutablePatch.zero_abs64`, `ExecutableSectionLayout.address`,
  `ExecutableSectionLayout.offset`, `ExecutableSectionLayout.size`, `ExecutableShared.dynamic_bits`, `ExecutableShared.pie`,
  `ExecutableShared.relaxes_tls`, `ExecutableShared.scope`, `ExecutableShared.symbolic_mode`, `ExecutableShared.tlsgd_slots`

### write: enumerators

- executable.c, used by debug in ld: `EXECUTABLE_SECTION_DEBUG_ARANGES`, `EXECUTABLE_SECTION_DEBUG_FRAME`, `EXECUTABLE_SECTION_DEBUG_GNU_PUBNAMES`,
  `EXECUTABLE_SECTION_DEBUG_GNU_PUBTYPES`, `EXECUTABLE_SECTION_DEBUG_LOC`, `EXECUTABLE_SECTION_DEBUG_LOCLISTS`, `EXECUTABLE_SECTION_DEBUG_MACINFO`,
  `EXECUTABLE_SECTION_DEBUG_MACRO`, `EXECUTABLE_SECTION_DEBUG_NAMES`, `EXECUTABLE_SECTION_DEBUG_PUBNAMES`, `EXECUTABLE_SECTION_DEBUG_PUBTYPES`,
  `EXECUTABLE_SECTION_DEBUG_RANGES`, `EXECUTABLE_SECTION_DEBUG_TYPES`
- executable.c, used by debug daemon in ld: `EXECUTABLE_SECTION_DEBUG_ABBREV`, `EXECUTABLE_SECTION_DEBUG_ADDR`, `EXECUTABLE_SECTION_DEBUG_INFO`,
  `EXECUTABLE_SECTION_DEBUG_LINE`, `EXECUTABLE_SECTION_DEBUG_LINE_STR`, `EXECUTABLE_SECTION_DEBUG_RNGLISTS`, `EXECUTABLE_SECTION_DEBUG_STR`,
  `EXECUTABLE_SECTION_DEBUG_STR_OFFSETS`, `EXECUTABLE_SECTION_SYMTAB`
- executable.c, used by place in ld: `EXECUTABLE_INSERT_AFTER_BSS`, `EXECUTABLE_INSERT_AFTER_DATA`, `EXECUTABLE_INSERT_AFTER_TEXT`,
  `EXECUTABLE_INSERT_BEFORE_DATA`, `EXECUTABLE_INSERT_BEFORE_TEXT`, `EXECUTABLE_INSERT_COUNT`
- executable.c, used by daemon in ld: `EXECUTABLE_SECTION_COUNT`, `EXECUTABLE_SECTION_DYNSYM`, `EXECUTABLE_SECTION_EH_FRAME_HDR`
- executable.c, used by driver in ld: `EXECUTABLE_ERROR_MEMORY`, `EXECUTABLE_PHASES`
- executable.c, used by driver daemon in ld: `EXECUTABLE_CAUSE_NONE`, `EXECUTABLE_ERROR_NONE`

### write: macros

- executable.c, used by debug in ld: `BUSTER_EXECUTABLE_DEBUG_ABS32`, `BUSTER_EXECUTABLE_DEBUG_ABS64`, `BUSTER_EXECUTABLE_DEBUG_DTPOFF32`,
  `BUSTER_EXECUTABLE_DEBUG_DTPOFF64`, `BUSTER_EXECUTABLE_DEBUG_NOTHING`, `BUSTER_EXECUTABLE_DEBUG_STRING_OWN`
- executable.c, used by debug literals in ld: `BUSTER_EXECUTABLE_DEBUG_STRING`, `BUSTER_EXECUTABLE_DEBUG_STRING_BUCKET`,
  `BUSTER_EXECUTABLE_DEBUG_STRING_COMPACT_LIMIT`, `BUSTER_EXECUTABLE_DEBUG_STRING_SHIFT`
- executable.c, used by place in ld: `BUSTER_EXECUTABLE_INSERTED_NAME_BYTES`, `BUSTER_EXECUTABLE_INSERTED_SECTIONS`, `BUSTER_EXECUTABLE_INT3`,
  `BUSTER_EXECUTABLE_MAX_ALIGNMENT_LOG2`
- executable.c, used by unwind in ld: `BUSTER_EXECUTABLE_EH_PE_PCREL_SDATA4`, `BUSTER_EXECUTABLE_EH_PE_PCREL_SDATA8`,
  `BUSTER_EXECUTABLE_MAX_ATOM_BYTES`
- executable.c, used by debug daemon in ld: `BUSTER_EXECUTABLE_DEBUG_PLACE`
- executable.c, used by debug gc in ld: `BUSTER_EXECUTABLE_DEBUG_VALUE_MASK`
- executable.c, used by debug literals daemon in ld: `BUSTER_EXECUTABLE_DEBUG_STRING_COMPACT_MASK`
- executable.c, used by debug literals gc in ld: `BUSTER_EXECUTABLE_DEBUG_SYMBOL`
- executable.c, used by debug literals gc daemon in ld: `BUSTER_EXECUTABLE_DEBUG_CLASS_SHIFT`
- executable.c, used by debug literals gc driver daemon in ld: `BUSTER_EXECUTABLE_DEBUG_KINDS`
- executable.c, used by driver in ld: `BUSTER_EXECUTABLE_INSERTED_NOTES`
- executable.c, used by options in ld: `BUSTER_EXECUTABLE_BUILD_ID_NONE`
- executable.c, used by relink daemon in ld: `BUSTER_EXECUTABLE_BUILD_ID_BYTES`
- executable_impl.c, used by daemon in ld: `BUSTER_EXECUTABLE_SCOPE_IMPORTS`, `BUSTER_EXECUTABLE_SCOPE_SHARED`, `BUSTER_EXECUTABLE_SCOPE_STATIC`

## options

5 functions, 1 type, 45 fields.

### options: functions

- linker_options.c, used by driver in ld: `linker_options_diagnose`, `linker_options_finish`, `linker_options_parse`, `linker_options_single_dash`
- linker_options.c, used by daemon in ld: `linker_options_prints_version`

### options: types

- linker_options.c, used by driver in ld: `LinkerOptions`

### options: fields

- linker_options.c, used by driver in ld: `LinkerOptions.allow_multiple`, `LinkerOptions.bind_now`, `LinkerOptions.build_id`,
  `LinkerOptions.build_id_given`, `LinkerOptions.build_id_length`, `LinkerOptions.build_id_style`, `LinkerOptions.build_id_warn`,
  `LinkerOptions.common_page_size`, `LinkerOptions.discard_locals`, `LinkerOptions.emit_relocs`, `LinkerOptions.entry`, `LinkerOptions.error`,
  `LinkerOptions.exclude_lib_count`, `LinkerOptions.exclude_libs`, `LinkerOptions.executable_stack`, `LinkerOptions.fatal_warnings`,
  `LinkerOptions.flags_1`, `LinkerOptions.has_text_base`, `LinkerOptions.hash_style`, `LinkerOptions.max_page_size`, `LinkerOptions.no_eh_frame_hdr`,
  `LinkerOptions.no_relro`, `LinkerOptions.no_undefined`, `LinkerOptions.no_undefined_given`, `LinkerOptions.nocopyreloc`, `LinkerOptions.notext`,
  `LinkerOptions.old_dtags`, `LinkerOptions.origin`, `LinkerOptions.orphan_handling`, `LinkerOptions.pack_relative_relocs`,
  `LinkerOptions.path_capacity`, `LinkerOptions.path_count`, `LinkerOptions.paths`, `LinkerOptions.print_emulations`, `LinkerOptions.print_version`,
  `LinkerOptions.refuse_shlib_undefined`, `LinkerOptions.resource`, `LinkerOptions.rpath_link`, `LinkerOptions.runpath`,
  `LinkerOptions.separate_code`, `LinkerOptions.shlib_undefined_given`, `LinkerOptions.stack_size`, `LinkerOptions.symbolic`,
  `LinkerOptions.text_base`, `LinkerOptions.version`

## order

5 functions.

### order: functions

- foreign_order.c, used by resolve in ld: `foreign_order_histogram_direct`, `foreign_order_scatter_direct`, `foreign_order_sort`
- foreign_order.c, used by convert in ld: `foreign_order_digits`, `foreign_order_values`

## resolve

20 functions, 11 types, 154 fields, 24 enumerators, 14 macros.

### resolve: functions

- foreign.c, used by convert in ld: `foreign_library_name`, `foreign_link_order_lanes`, `foreign_now`, `foreign_prefetch_sections`,
  `foreign_symbol_object`
- foreign.c, used by driver in ld: `foreign_arguments`, `foreign_ask`, `foreign_begin`, `foreign_open_first`, `foreign_run_lanes`
- foreign.c, used by driver daemon in ld: `foreign_answer`, `foreign_lane_main`, `foreign_release`, `foreign_tick`
- foreign.c, used by daemon in ld: `foreign_file_identity`, `foreign_file_times`
- foreign.c, used by convert driver in ld: `foreign_find_name`
- foreign.c, used by convert gc in ld: `foreign_symbol_round`
- foreign.c, used by convert place driver in ld: `foreign_string`
- foreign.c, used by driver daemon entry in ld: `foreign_starts_with`

### resolve: types

- foreign.c, used by driver in ld: `ForeignAnswer`, `ForeignAskedList`, `ForeignCommand`, `ForeignDefsym`, `ForeignFailure`, `ForeignFlowRound`
- foreign.c, used by daemon in ld: `ForeignAsked`, `ForeignFileTimes`
- foreign.c, used by convert in ld: `ForeignWinnerMeta`
- foreign.c, used by convert daemon in ld: `ForeignFileIdentity`
- foreign.c, used by driver daemon in ld: `Foreign`

### resolve: fields

- foreign.c, used by driver in ld: `Foreign.cache`, `Foreign.command`, `Foreign.script_entry`, `Foreign.script_version_global_count`,
  `Foreign.script_version_globals`, `Foreign.script_version_local_count`, `Foreign.script_version_locals`, `Foreign.searched`,
  `Foreign.searched_paths`, `ForeignArchive.member_count`, `ForeignAskedList.begun`, `ForeignCommand.argument_count`, `ForeignCommand.defsym_count`,
  `ForeignCommand.defsyms`, `ForeignCommand.elf32`, `ForeignCommand.library_versions`, `ForeignCommand.output_shared`,
  `ForeignCommand.refuse_shlib_undefined`, `ForeignCommand.rpath_link`, `ForeignCommand.runpath`, `ForeignCommand.sysroot`,
  `ForeignCommand.undefined`, `ForeignCommand.undefined_count`, `ForeignCommand.wrap`, `ForeignCommand.wrap_count`, `ForeignFailure.argument`,
  `ForeignFailure.detail`, `ForeignFailure.detail_length`, `ForeignFailure.import`, `ForeignFailure.input`, `ForeignFailure.library`,
  `ForeignFailure.member`, `ForeignFailure.provider`, `ForeignFailure.reference`, `ForeignFailure.system_error`, `ForeignInput.flags`,
  `ForeignLane.nanoseconds`, `ForeignLibrary.versions`
- foreign.c, used by convert in ld: `Foreign.script_assignment_count`, `Foreign.script_assignments`, `ForeignNames.common_alignment`,
  `ForeignNames.common_size`, `ForeignNames.definitions`, `ForeignNames.hash`, `ForeignNames.order`, `ForeignNames.symbol`, `ForeignNames.visibility`,
  `ForeignObject.abi_note_section`, `ForeignObject.alloc_section_count`, `ForeignObject.classed_bits`, `ForeignObject.discarded_alloc_count`,
  `ForeignObject.eh_frame_rela_section`, `ForeignObject.eh_frame_section`, `ForeignObject.excluded_allocated`, `ForeignObject.link_order_section`,
  `ForeignObject.name_matches`, `ForeignObject.position`, `ForeignObject.priority_section_count`, `ForeignObject.relocation_bytes`,
  `ForeignObject.sections_validated`, `ForeignSymbols.info`, `ForeignSymbols.section`, `ForeignWinnerMeta.info`, `ForeignWinnerMeta.other`,
  `ForeignWinnerMeta.section`, `ForeignWinnerMeta.size`, `ForeignWinnerMeta.value`
- foreign.c, used by daemon in ld: `Foreign.arena`, `ForeignAsked.answer`, `ForeignAsked.identity`, `ForeignAsked.path`, `ForeignAsked.previous`,
  `ForeignAsked.size`, `ForeignAsked.times`, `ForeignAskedList.count`, `ForeignAskedList.last`, `ForeignAskedList.lost`,
  `ForeignCommand.library_path_variable`, `ForeignCommand.run_path_variable`, `ForeignFileTimes.changed`, `ForeignFileTimes.modified`,
  `ForeignFileTimes.young`, `ForeignInput.borrowed`, `ForeignInput.given`, `ForeignInput.times`, `ForeignLane.arena`, `ForeignLane.asked`
- foreign.c, used by convert driver in ld: `Foreign.flow`, `Foreign.libraries`, `Foreign.library_count`, `ForeignDefsym.label`, `ForeignDefsym.name`,
  `ForeignDefsym.target`, `ForeignDefsym.value`, `ForeignInput.name`, `ForeignLibrary.input`, `ForeignLibrary.library`, `ForeignLibrary.needed`,
  `ForeignNames.bytes`, `ForeignNames.flags`, `ForeignNames.length`, `ForeignNames.library`, `ForeignNames.resolution`, `ForeignNames.winner`,
  `ForeignObject.rare`, `ForeignWinnerMeta.object`
- foreign.c, used by convert gc in ld: `Foreign.started`, `ForeignObject.global_begin`, `ForeignObject.global_count`, `ForeignRound.first_symbol`,
  `ForeignRound.symbols`, `ForeignSymbols.name_id`
- foreign.c, used by debug in ld: `ForeignObject.debug_relocation_count`, `ForeignObject.debug_relocations`, `ForeignObject.debug_relocations_known`,
  `ForeignObject.debug_section_begin`, `ForeignObject.debug_section_end`, `ForeignObject.no_debug`
- foreign.c, used by convert daemon in ld: `ForeignFileIdentity.device`, `ForeignFileIdentity.inode`, `ForeignInput.identity`, `ForeignObject.bytes`
- foreign.c, used by convert gc driver in ld: `Foreign.failure`, `Foreign.names`, `ForeignFailure.error`, `ForeignNames.count`
- foreign.c, used by convert place driver daemon in ld: `Foreign.inputs`, `ForeignInput.kind`, `ForeignInput.path`, `ForeignObject.input`
- foreign.c, used by place driver in ld: `Foreign.archive_count`, `Foreign.archives`, `ForeignArchive.members`, `ForeignInput.item`
- foreign.c, used by convert driver daemon in ld: `Foreign.input_count`, `Foreign.lanes`, `ForeignInput.bytes`
- foreign.c, used by gc relink in ld: `ForeignObject.group_count`, `ForeignObject.group_list`, `ForeignObject.group_sections`
- foreign.c, used by convert relink in ld: `ForeignObject.reloc_sizes`, `ForeignObject.reloc_targets`
- foreign.c, used by debug convert gc place relink driver daemon in ld: `ForeignObject.elf`, `ForeignObject.library`
- foreign.c, used by debug convert gc relink in ld: `ForeignObject.relocation_count`, `ForeignObject.relocations`
- foreign.c, used by debug convert literals gc place relink driver daemon in ld: `Foreign.object_count`, `Foreign.objects`
- foreign.c, used by convert literals gc driver daemon in ld: `ForeignObject.first_global`
- foreign.c, used by convert place driver in ld: `ForeignInput.lone`
- foreign.c, used by debug convert gc relink driver daemon in ld: `ForeignObject.symbols`
- foreign.c, used by debug convert relink driver daemon in ld: `ForeignObject.discarded`
- foreign.c, used by driver daemon in ld: `Foreign.lane_states`
- foreign.c, used by place driver daemon in ld: `ForeignObject.member`

### resolve: enumerators

- foreign.c, used by driver in ld: `FOREIGN_ANSWER_NOTHING`, `FOREIGN_ERROR_ARGUMENTS`, `FOREIGN_ERROR_LIBRARY_UNDEFINED`,
  `FOREIGN_ERROR_LIBRARY_VERSION`, `FOREIGN_ERROR_PLUGIN`, `FOREIGN_ERROR_STATIC`, `FOREIGN_KIND_LIBRARY`, `FOREIGN_KIND_NONE`, `FOREIGN_PHASES`
- foreign.c, used by convert in ld: `FOREIGN_RESOLUTION_COMMON`, `FOREIGN_RESOLUTION_SHARED`, `FOREIGN_RESOLUTION_STRONG`, `FOREIGN_RESOLUTION_WEAK`,
  `FOREIGN_RESOLUTION_WEAK_UNDEFINED`
- foreign.c, used by driver daemon in ld: `FOREIGN_ANSWER_READ`, `FOREIGN_FLOW_END`, `FOREIGN_FLOW_LITERALS`, `FOREIGN_FLOW_RESOLVE`,
  `FOREIGN_FLOW_WRITE`
- foreign.c, used by convert driver in ld: `FOREIGN_RESOLUTION_UNDEFINED`
- foreign.c, used by convert driver daemon in ld: `FOREIGN_FLOW_CONVERT`
- foreign.c, used by convert gc driver in ld: `FOREIGN_ERROR_NONE`
- foreign.c, used by convert place driver in ld: `FOREIGN_KIND_ARCHIVE`
- foreign.c, used by daemon in ld: `FOREIGN_KIND_OBJECT`

### resolve: macros

- foreign.c, used by convert in ld: `BUSTER_FOREIGN_ABI_NOTE_UNKNOWN`, `BUSTER_FOREIGN_NAME_PLAIN_REFERENCED`, `BUSTER_FOREIGN_NAME_TLS_REFERENCED`,
  `BUSTER_FOREIGN_NAME_VERSIONED_ONLY`, `BUSTER_FOREIGN_RARE_CRT`, `BUSTER_FOREIGN_RARE_NOTE`, `BUSTER_FOREIGN_RARE_REVERSED`,
  `BUSTER_FOREIGN_RARE_UNALLOCATED`, `BUSTER_FOREIGN_RARE_VERSIONED`, `BUSTER_FOREIGN_SECTION_ABS`
- foreign.c, used by convert driver in ld: `BUSTER_FOREIGN_NAME_REGULAR_REFERENCED`, `BUSTER_FOREIGN_NAME_REGULAR_WEAK_REFERENCED`
- foreign.c, used by driver in ld: `BUSTER_FOREIGN_INPUT_LIBRARY`, `BUSTER_FOREIGN_RARE_WARNING`

## unwind

5 functions, 4 types, 23 fields, 5 enumerators.

### unwind: functions

- foreign_unwind.c, used by gc in ld: `foreign_unwind_prune`, `foreign_unwind_record_at`
- foreign_unwind.c, used by convert in ld: `foreign_unwind_prune_mode`
- foreign_unwind.c, used by convert daemon in ld: `foreign_unwind_orphans`
- foreign_unwind.c, used by convert gc in ld: `foreign_unwind_offset`

### unwind: types

- foreign_unwind.c, used by convert gc in ld: `ForeignUnwindInput`, `ForeignUnwindRecord`, `ForeignUnwindResult`
- foreign_unwind.c, used by converted gc in ld: `ForeignUnwind`

### unwind: fields

- foreign_unwind.c, used by convert gc in ld: `ForeignUnwind.record_count`, `ForeignUnwind.records`, `ForeignUnwindInput.bytes`,
  `ForeignUnwindInput.relocation_count`, `ForeignUnwindInput.relocations`, `ForeignUnwindInput.section_count`, `ForeignUnwindInput.sections`,
  `ForeignUnwindInput.symbols`, `ForeignUnwindResult.error`, `ForeignUnwindResult.offset`
- foreign_unwind.c, used by gc in ld: `ForeignUnwind.fde_count`, `ForeignUnwindRecord.atom`, `ForeignUnwindRecord.cie_offset`,
  `ForeignUnwindRecord.kind`, `ForeignUnwindRecord.length`, `ForeignUnwindRecord.new_offset`, `ForeignUnwindRecord.old_offset`
- foreign_unwind.c, used by convert in ld: `ForeignUnwind.borrowed`, `ForeignUnwind.relocation_count`, `ForeignUnwind.relocations`,
  `ForeignUnwindResult.relocation`
- foreign_unwind.c, used by convert gc daemon in ld: `ForeignUnwind.bytes`, `ForeignUnwind.old_length`

### unwind: enumerators

- foreign_unwind.c, used by gc in ld: `FOREIGN_UNWIND_CIE`, `FOREIGN_UNWIND_FDE`, `FOREIGN_UNWIND_TERMINATOR`
- foreign_unwind.c, used by convert gc in ld: `FOREIGN_UNWIND_ERROR_MEMORY`, `FOREIGN_UNWIND_ERROR_NONE`

## converted

7 types, 81 fields, 29 enumerators.

### converted: types

- foreign_link.c, used by convert in ld: `ForeignLinkBound`, `ForeignLinkBounds`
- foreign_link.c, used by convert gc driver daemon in ld: `ForeignLink`
- foreign_link.c, used by debug convert gc relink driver in ld: `ForeignLinkResult`
- foreign_link.c, used by debug convert literals gc in ld: `ForeignLinkError`
- foreign_link.c, used by driver in ld: `ForeignVersionNode`
- foreign_unwind_link.c, used by convert gc in ld: `ForeignLinkUnwind`

### converted: fields

- foreign_link.c, used by convert in ld: `ForeignLink.allow_multiple`, `ForeignLink.copies`, `ForeignLink.copy_count`,
  `ForeignLink.copy_export_count`, `ForeignLink.copy_exports`, `ForeignLink.crt_first`, `ForeignLink.crt_last`, `ForeignLink.defsym_count`,
  `ForeignLink.defsyms`, `ForeignLink.exclude_lib_count`, `ForeignLink.exclude_libs`, `ForeignLink.no_copy_reloc`, `ForeignLink.no_undefined`,
  `ForeignLink.pack_relative_relocs`, `ForeignLink.rare`, `ForeignLink.symbolic`, `ForeignLink.symver_version_count`, `ForeignLink.symver_versions`,
  `ForeignLink.unwind_changed_symbol`, `ForeignLink.unwind_has_changed`, `ForeignLink.unwind_has_global_changed`, `ForeignLink.version_alias_count`,
  `ForeignLink.version_alias_for`, `ForeignLink.version_aliases`, `ForeignLink.version_aliases_created`, `ForeignLink.version_base`,
  `ForeignLink.version_global_count`, `ForeignLink.version_globals`, `ForeignLink.version_local_count`, `ForeignLink.version_locals`,
  `ForeignLink.version_node_count`, `ForeignLink.version_nodes`, `ForeignLinkBound.relocation_section`, `ForeignLinkBounds.deferred`,
  `ForeignLinkBounds.defined`, `ForeignLinkBounds.group_atoms`, `ForeignLinkBounds.group_sizes`, `ForeignLinkBounds.name_count`,
  `ForeignLinkBounds.name_groups`, `ForeignLinkBounds.names`, `ForeignLinkBounds.stops`
- foreign_link.c, used by convert driver in ld: `ForeignLink.phase_nanoseconds`, `ForeignLinkResult.definition`,
  `ForeignLinkResult.definition_section`, `ForeignLinkResult.discarded_section`, `ForeignLinkResult.has_place`, `ForeignLinkResult.place_offset`,
  `ForeignLinkResult.symbol_name`, `ForeignLinkResult.tls_definition`, `ForeignVersionNode.global_count`, `ForeignVersionNode.globals`,
  `ForeignVersionNode.local_count`, `ForeignVersionNode.locals`, `ForeignVersionNode.name`, `ForeignVersionNode.parent`
- foreign_link.c, used by convert relink in ld: `ForeignLink.bounds`, `ForeignLinkBound.base`, `ForeignLinkBound.object`, `ForeignLinkBound.section`,
  `ForeignLinkBounds.group_begin`, `ForeignLinkBounds.group_count`, `ForeignLinkBounds.sections`
- foreign_link.c, used by convert gc driver in ld: `ForeignLink.dynamic`, `ForeignLink.runtime`, `ForeignLinkResult.name`
- foreign_link.c, used by convert gc in ld: `ForeignLink.library_versions`, `ForeignLink.unwind`
- foreign_link.c, used by convert gc relink driver in ld: `ForeignLink.gnu_property`, `ForeignLink.gnu_property_bytes`
- foreign_link.c, used by convert relink driver in ld: `ForeignLink.script`, `ForeignLinkResult.place_section`
- foreign_link.c, used by convert gc place driver in ld: `ForeignLink.names`
- foreign_link.c, used by convert literals gc place relink driver daemon in ld: `ForeignLink.link`
- foreign_link.c, used by debug convert gc driver in ld: `ForeignLinkResult.import`
- foreign_link.c, used by debug convert gc place relink driver daemon in ld: `ForeignLink.objects`
- foreign_link.c, used by debug convert gc relink driver in ld: `ForeignLinkResult.object`
- foreign_link.c, used by debug convert literals gc driver daemon in ld: `ForeignLink.debug`
- foreign_link.c, used by debug convert literals gc relink driver in ld: `ForeignLinkResult.error`
- foreign_unwind_link.c, used by convert gc in ld: `ForeignLinkUnwind.next`, `ForeignLinkUnwind.section`
- foreign_unwind_link.c, used by convert gc daemon in ld: `ForeignLinkUnwind.plan`

### converted: enumerators

- foreign_link.c, used by convert in ld: `FOREIGN_LINK_ERROR_DUPLICATE`, `FOREIGN_LINK_ERROR_LINK_ORDER`, `FOREIGN_LINK_PHASE_CHECK`,
  `FOREIGN_LINK_PHASE_COPIES`, `FOREIGN_LINK_PHASE_DEBUG`, `FOREIGN_LINK_PHASE_EXPORTS`, `FOREIGN_LINK_PHASE_MAPS`, `FOREIGN_LINK_PHASE_NAMES`,
  `FOREIGN_LINK_PHASE_RELOCATIONS`, `FOREIGN_LINK_PHASE_SECTIONS`, `FOREIGN_LINK_PHASE_UNWIND`
- foreign_link.c, used by convert driver in ld: `FOREIGN_LINK_ERROR_COPY_PROTECTED`, `FOREIGN_LINK_ERROR_DEFSYM`,
  `FOREIGN_LINK_ERROR_DISCARDED_REFERENCE`, `FOREIGN_LINK_ERROR_EXEC_STACK`, `FOREIGN_LINK_ERROR_IFUNC`, `FOREIGN_LINK_ERROR_PREINIT`,
  `FOREIGN_LINK_ERROR_TLS_MISMATCH`, `FOREIGN_LINK_PHASES`
- foreign_link.c, used by convert gc in ld: `FOREIGN_LINK_ERROR_INPUT`, `FOREIGN_LINK_ERROR_LINK`, `FOREIGN_LINK_ERROR_UNDEFINED`
- foreign_link.c, used by debug convert literals gc in ld: `FOREIGN_LINK_ERROR_CAPACITY`, `FOREIGN_LINK_ERROR_MEMORY`
- foreign_link.c, used by debug convert in ld: `FOREIGN_LINK_ERROR_IMPORT`
- foreign_link.c, used by debug convert gc relink driver in ld: `FOREIGN_LINK_ERROR_UNSUPPORTED`
- foreign_link.c, used by debug convert literals gc driver in ld: `FOREIGN_LINK_ERROR_NONE`
- foreign_link.c, used by debug driver in ld: `FOREIGN_LINK_ERROR_COMPRESSION`
- foreign_link.c, used by relink driver in ld: `FOREIGN_LINK_ERROR_EXCLUDED`

## debug

14 functions, 2 inline functions, 3 types, 27 fields, 3 macros.

### debug: functions

- foreign_debug.c, used by convert in ld: `foreign_debug_build`, `foreign_debug_check_lanes`, `foreign_debug_check_reduce`, `foreign_debug_finish`,
  `foreign_debug_first_failure`, `foreign_debug_inflate_lanes`, `foreign_debug_plan`, `foreign_debug_resolve_lanes`, `foreign_debug_strings_lanes`,
  `foreign_debug_strings_result`
- foreign_debug.c, used by daemon in ld: `foreign_debug_kind`
- foreign_debug_strings.c, used by literals in ld: `foreign_debug_string_capacity`, `foreign_debug_string_proceed`, `foreign_debug_strings_merge`

### debug: inline functions

- foreign_debug_strings.c, used by literals in ld: `foreign_debug_string_hash`, `foreign_debug_string_same_ptr`

### debug: types

- foreign_debug.c, used by convert in ld: `ForeignDebugPlan`
- foreign_debug_strings.c, used by literals in ld: `ForeignDebugStringPool`, `ForeignDebugStringSection`

### debug: fields

- foreign_debug.c, used by convert in ld: `ForeignDebugPlan.stream_count`, `ForeignDebugPlan.stream_results`
- foreign_debug_strings.c, used by literals in ld: `ForeignDebugStringPool.align_mask`, `ForeignDebugStringPool.allow_compact`,
  `ForeignDebugStringPool.arena`, `ForeignDebugStringPool.costs`, `ForeignDebugStringPool.count`, `ForeignDebugStringPool.end`,
  `ForeignDebugStringPool.limit`, `ForeignDebugStringPool.result`, `ForeignDebugStringPool.sections`, `ForeignDebugStringPool.strings`,
  `ForeignDebugStringSection.bytes`, `ForeignDebugStringSection.compact_strings`, `ForeignDebugStringSection.index`,
  `ForeignDebugStringSection.kept_base`, `ForeignDebugStringSection.kept_bytes`, `ForeignDebugStringSection.section`,
  `ForeignDebugStringSection.strings`
- foreign_debug_strings.c, used by literals daemon in ld: `ForeignDebugStringPool.mask`, `ForeignDebugStringPool.merged`,
  `ForeignDebugStringPool.merged_bytes`, `ForeignDebugStringPool.slot_places`, `ForeignDebugStringPool.table`, `ForeignDebugStringSection.count`,
  `ForeignDebugStringSection.size`
- foreign_debug_strings.c, used by daemon in ld: `ForeignDebugStringPool.hashes`

### debug: macros

- foreign_debug_strings.c, used by literals in ld: `BUSTER_FOREIGN_DEBUG_STRING_OCCURRENCE_MASK`, `BUSTER_FOREIGN_DEBUG_STRING_SECTIONS`,
  `BUSTER_FOREIGN_DEBUG_STRING_TAG_SHIFT`

## convert

7 functions, 2 types, 31 fields.

### convert: functions

- foreign_link.c, used by driver in ld: `foreign_link_build_for_gc`, `foreign_link_build_kind`, `foreign_link_publish_orders`
- foreign_link.c, used by gc in ld: `foreign_link_orders`
- foreign_link.c, used by place in ld: `foreign_link_name_id`
- foreign_link_lanes.c, used by driver daemon in ld: `foreign_link_lane`
- foreign_unwind_link.c, used by gc daemon in ld: `foreign_link_unwind`

### convert: types

- foreign_link.c, used by driver in ld: `ForeignLinkOptions`
- foreign_link.c, used by gc in ld: `ForeignLinkOrders`

### convert: fields

- foreign_link.c, used by driver in ld: `ForeignLinkOptions.allow_multiple`, `ForeignLinkOptions.applies_irelative`,
  `ForeignLinkOptions.concatenate_debug_strings`, `ForeignLinkOptions.defsym_count`, `ForeignLinkOptions.defsyms`, `ForeignLinkOptions.dynamic_list`,
  `ForeignLinkOptions.dynamic_list_count`, `ForeignLinkOptions.emit_relocs`, `ForeignLinkOptions.entry`, `ForeignLinkOptions.exclude_lib_count`,
  `ForeignLinkOptions.exclude_libs`, `ForeignLinkOptions.executable_stack`, `ForeignLinkOptions.export_dynamic`, `ForeignLinkOptions.no_copy_reloc`,
  `ForeignLinkOptions.no_undefined`, `ForeignLinkOptions.pack_relative_relocs`, `ForeignLinkOptions.relink`, `ForeignLinkOptions.script`,
  `ForeignLinkOptions.skip_local_hashes`, `ForeignLinkOptions.strip_debug`, `ForeignLinkOptions.symbolic`, `ForeignLinkOptions.version_base`,
  `ForeignLinkOptions.version_global_count`, `ForeignLinkOptions.version_globals`, `ForeignLinkOptions.version_local_count`,
  `ForeignLinkOptions.version_locals`, `ForeignLinkOptions.version_node_count`, `ForeignLinkOptions.version_nodes`
- foreign_link.c, used by gc in ld: `ForeignLinkOrders.count`, `ForeignLinkOrders.dependent`, `ForeignLinkOrders.linked`

## literals

5 functions, 2 inline functions, 1 type, 9 fields, 1 macro.

### literals: functions

- foreign_literals.c, used by daemon in ld: `foreign_literals_linear`, `foreign_literals_place`
- foreign_literals.c, used by driver in ld: `foreign_literals_begin`, `foreign_literals_follow`
- foreign_literals.c, used by driver daemon in ld: `foreign_literals_lane`

### literals: inline functions

- foreign_literals.c, used by daemon in ld: `foreign_literals_addend`, `foreign_literals_bytes`

### literals: types

- foreign_literals.c, used by driver daemon in ld: `ForeignLiterals`

### literals: fields

- foreign_literals.c, used by daemon in ld: `ForeignLiterals.homes`, `ForeignLiterals.maps`, `ForeignLiterals.pool_begin`, `ForeignLiterals.pool_of`,
  `ForeignLiterals.pools`, `ForeignLiterals.sections`, `ForeignLiterals.sections_of`, `ForeignLiterals.whole_count`
- foreign_literals.c, used by driver in ld: `ForeignLiterals.error`

### literals: macros

- foreign_literals.c, used by daemon in ld: `BUSTER_FOREIGN_LITERAL_POOLS`

## gc

1 function, 1 type, 1 field.

### gc: functions

- foreign_gc_link.c, used by driver in ld: `foreign_gc_link`

### gc: types

- foreign_gc.c, used by driver in ld: `ForeignGcRoots`

### gc: fields

- foreign_gc.c, used by driver in ld: `ForeignGcRoots.entry`

## place

3 functions, 1 type, 7 fields, 1 macro.

### place: functions

- foreign_place.c, used by driver in ld: `foreign_place`, `foreign_place_keeps`, `foreign_place_script_valid`

### place: types

- foreign_place.c, used by driver in ld: `ForeignPlaceRequest`

### place: fields

- foreign_place.c, used by driver in ld: `ForeignPlaceRequest.order`, `ForeignPlaceRequest.order_count`, `ForeignPlaceRequest.ordered`,
  `ForeignPlaceRequest.paths`, `ForeignPlaceRequest.quiet_order`, `ForeignPlaceRequest.script_count`, `ForeignPlaceRequest.scripts`

### place: macros

- foreign_place.c, used by driver in ld: `BUSTER_FOREIGN_PLACE_SCRIPTS`

## relink

1 function, 1 type, 3 fields.

### relink: functions

- foreign_relink.c, used by driver in ld: `foreign_relink_write`

### relink: types

- foreign_relink.c, used by driver in ld: `ForeignRelinkBuildId`

### relink: fields

- foreign_relink.c, used by driver in ld: `ForeignRelinkBuildId.bytes`, `ForeignRelinkBuildId.length`, `ForeignRelinkBuildId.style`

## driver

10 functions, 2 types, 41 fields, 1 macro.

### driver: functions

- foreign_driver.c, used by daemon in ld: `foreign_driver_arguments`, `foreign_driver_asked_lanes`, `foreign_driver_cpus`, `foreign_driver_link`,
  `foreign_driver_now`, `foreign_driver_thp_begin`, `foreign_driver_thp_end`, `foreign_driver_usage`, `foreign_driver_write_lane`
- foreign_driver.c, used by entry in ld: `run_foreign_link`

### driver: types

- foreign_driver.c, used by daemon in ld: `ForeignDriver`, `ForeignDriverRun`

### driver: fields

- foreign_driver.c, used by daemon in ld: `ForeignDriver.asked`, `ForeignDriver.command`, `ForeignDriver.gc`, `ForeignDriver.help`,
  `ForeignDriver.incremental`, `ForeignDriver.interpreter`, `ForeignDriver.kind`, `ForeignDriver.map_path`, `ForeignDriver.output`,
  `ForeignDriver.print_map`, `ForeignDriver.strip_all`, `ForeignDriver.strip_debug`, `ForeignDriverRun.arena`, `ForeignDriverRun.arguments_end`,
  `ForeignDriverRun.asked_lanes`, `ForeignDriverRun.begin`, `ForeignDriverRun.cache`, `ForeignDriverRun.cached_interpreter`,
  `ForeignDriverRun.capture`, `ForeignDriverRun.capture_state`, `ForeignDriverRun.driver`, `ForeignDriverRun.flow_override`,
  `ForeignDriverRun.lanes_end`, `ForeignDriverRun.most`, `ForeignDriverRun.names`, `ForeignDriverRun.open_pre_end`, `ForeignDriverRun.out_arena`,
  `ForeignDriverRun.out_captured`, `ForeignDriverRun.out_converted`, `ForeignDriverRun.out_driver`, `ForeignDriverRun.out_entry_symbol`,
  `ForeignDriverRun.out_foreign`, `ForeignDriverRun.out_literals`, `ForeignDriverRun.out_names`, `ForeignDriverRun.out_slot_count`,
  `ForeignDriverRun.out_slot_sizes`, `ForeignDriverRun.out_written`, `ForeignDriverRun.result`, `ForeignDriverRun.session_lanes`,
  `ForeignDriverRun.succeeded`, `ForeignDriverRun.terminal`

### driver: macros

- foreign_driver.c, used by daemon in ld: `BUSTER_FOREIGN_DRIVER_LANES`

## wire

3 types, 10 fields, 7 enumerators, 2 macros.

### wire: types

- buster_ld_wire.h, used by daemon entry in ld ldc: `DaemonWireRequest`, `DaemonWireResponse`
- buster_ld_wire.h, used by daemon entry in ld: `DaemonRequestKind`

### wire: fields

- buster_ld_wire.h, used by daemon entry in ld ldc: `DaemonWireRequest.argc`, `DaemonWireRequest.device`, `DaemonWireRequest.inode`,
  `DaemonWireRequest.kind`, `DaemonWireRequest.magic`, `DaemonWireRequest.mask`, `DaemonWireRequest.payload_bytes`, `DaemonWireResponse.exit_code`,
  `DaemonWireResponse.magic`, `DaemonWireResponse.stderr_bytes`

### wire: enumerators

- buster_ld_wire.h, used by daemon entry in ld ldc: `DAEMON_CLIENT_DIRECTORY`, `DAEMON_CLIENT_LIBRARY_PATH`, `DAEMON_CLIENT_RUN_PATH`,
  `DAEMON_CLIENT_STRINGS`, `DAEMON_REQ_LINK`, `DAEMON_REQ_PING`, `DAEMON_REQ_STOP`

### wire: macros

- buster_ld_wire.h, used by daemon entry in ld ldc: `BUSTER_LD_MAGIC`, `BUSTER_LD_MAX_PAYLOAD`

## daemon

3 functions, 1 macro.

### daemon: functions

- buster_ld_daemon.c, used by entry in ld: `buster_ld_client_request`, `buster_ld_daemon_run`
- buster_ld_daemon.c, used by resolve in ld: `daemon_cache_map`

### daemon: macros

- buster_ld_daemon.c, used by entry in ld: `BUSTER_LD_LINK_LRU_MAX`

## opt_isa

66 macros.

### opt_isa: macros

- c_wavefront_opt_isa.h, used by capture in opt b1-test: `BUSTER_WF_ISA_AVX512VP2INTERSECT`, `BUSTER_WF_ISA_AVXVNNI`, `BUSTER_WF_ISA_CLFLUSHOPT`,
  `BUSTER_WF_ISA_CLWB`, `BUSTER_WF_ISA_CLZERO`, `BUSTER_WF_ISA_FSGSBASE`, `BUSTER_WF_ISA_INVPCID`, `BUSTER_WF_ISA_LAHF_SAHF`,
  `BUSTER_WF_ISA_MOVDIR64B`, `BUSTER_WF_ISA_MOVDIRI`, `BUSTER_WF_ISA_MWAITX`, `BUSTER_WF_ISA_PKU`, `BUSTER_WF_ISA_PREFETCHI`, `BUSTER_WF_ISA_PRFCHW`,
  `BUSTER_WF_ISA_RDPID`, `BUSTER_WF_ISA_RDPRU`, `BUSTER_WF_ISA_RDRND`, `BUSTER_WF_ISA_RDSEED`, `BUSTER_WF_ISA_SHSTK`, `BUSTER_WF_ISA_SSE4A`,
  `BUSTER_WF_ISA_WBNOINVD`, `BUSTER_WF_ISA_XSAVE`, `BUSTER_WF_ISA_XSAVEC`, `BUSTER_WF_ISA_XSAVEOPT`, `BUSTER_WF_ISA_XSAVES`,
  `BUSTER_WF_ISA_ZNVER5_TUNE`
- c_wavefront_opt_isa.h, used by capture opt_cli in opt b1-test: `BUSTER_WF_ISA_ADX`, `BUSTER_WF_ISA_AES`, `BUSTER_WF_ISA_AVX512BF16`,
  `BUSTER_WF_ISA_AVX512BITALG`, `BUSTER_WF_ISA_AVX512IFMA`, `BUSTER_WF_ISA_AVX512VNNI`, `BUSTER_WF_ISA_AVX512VPOPCNTDQ`, `BUSTER_WF_ISA_CRC32`,
  `BUSTER_WF_ISA_CX16`, `BUSTER_WF_ISA_F16C`, `BUSTER_WF_ISA_GFNI`, `BUSTER_WF_ISA_MOVBE`, `BUSTER_WF_ISA_SHA`, `BUSTER_WF_ISA_SSE3`,
  `BUSTER_WF_ISA_SSE4_2`, `BUSTER_WF_ISA_SSSE3`, `BUSTER_WF_ISA_VAES`
- c_wavefront_opt_isa.h, used by ir capture in opt b1-test b2-test: `BUSTER_WF_ISA_MASK_V2`, `BUSTER_WF_ISA_MASK_V3`, `BUSTER_WF_ISA_MASK_V4`,
  `BUSTER_WF_ISA_MASK_ZNVER5`
- c_wavefront_opt_isa.h, used by ir mop b2_verify capture enc enc_wide opt_cli in opt b1-test b2-test enc-test: `BUSTER_WF_ISA_AVX512BW`,
  `BUSTER_WF_ISA_AVX512DQ`, `BUSTER_WF_ISA_AVX512F`, `BUSTER_WF_ISA_AVX512VL`
- c_wavefront_opt_isa.h, used by capture enc_wide codegen opt_cli in opt b1-test enc-test: `BUSTER_WF_ISA_BMI`, `BUSTER_WF_ISA_BMI2`
- c_wavefront_opt_isa.h, used by capture enc_wide opt_cli in opt b1-test enc-test: `BUSTER_WF_ISA_PCLMUL`, `BUSTER_WF_ISA_VPCLMULQDQ`
- c_wavefront_opt_isa.h, used by mop capture enc enc_wide opt_cli in opt b1-test b2-test enc-test: `BUSTER_WF_ISA_AVX512VBMI`,
  `BUSTER_WF_ISA_AVX512VBMI2`
- c_wavefront_opt_isa.h, used by capture b1 enc_wide opt_cli in opt b1-test enc-test: `BUSTER_WF_ISA_LZCNT`
- c_wavefront_opt_isa.h, used by capture enc_wide in opt b1-test enc-test: `BUSTER_WF_ISA_SSE2`
- c_wavefront_opt_isa.h, used by ir b2_verify capture opt_cli in opt b1-test b2-test enc-test: `BUSTER_WF_ISA_AVX512CD`
- c_wavefront_opt_isa.h, used by ir capture in opt b1-test b2-test enc-test: `BUSTER_WF_ISA_MASK_X86_64`
- c_wavefront_opt_isa.h, used by ir mop capture enc enc_wide emit opt_cli in opt b1-test b2-test enc-test: `BUSTER_WF_ISA_AVX`
- c_wavefront_opt_isa.h, used by ir mop capture enc enc_wide opt_cli in opt b1-test b2-test enc-test: `BUSTER_WF_ISA_AVX2`
- c_wavefront_opt_isa.h, used by lower capture b1 enc_wide opt_cli in opt b1-test enc-test: `BUSTER_WF_ISA_POPCNT`
- c_wavefront_opt_isa.h, used by lower capture opt_cli in opt b1-test: `BUSTER_WF_ISA_SSE4_1`
- c_wavefront_opt_isa.h, used by mop capture enc opt_cli in opt b1-test b2-test enc-test: `BUSTER_WF_ISA_FMA`

## opt_state

14 types, 92 fields, 45 enumerators, 85 macros.

### opt_state: types

- c_wavefront_opt.h, used by capture in opt b1-test: `WfOptFieldMeta`, `WfOptIdentMeta`, `WfOptStructMeta`
- c_wavefront_opt.h, used by capture b1 opt in opt b1-test: `WfOptFnSig`, `WfOptType`, `WfOptTypeId`
- c_wavefront_opt.h, used by capture opt in opt b1-test: `WfOptDeclAttr`, `WfOptLineSpan`, `WfOptNameLog`
- c_wavefront_opt.h, used by capture b1 codegen opt_cli entry in opt b1-test: `WfOptCfg`
- c_wavefront_opt.h, used by engine capture b1 opt entry in opt b1-test: `WfOptCtx`
- c_wavefront_opt.h, used by lower capture b1 codegen opt in opt b1-test: `WfOptFnDesc`
- c_wavefront_opt.h, used by lower capture b1 opt opt_cli in opt b1-test: `WfOptUnitStore`
- c_wavefront_opt.h, used by opt in opt b1-test: `WfOptCaptureStats`

### opt_state: fields

- c_wavefront_opt.h, used by capture in opt b1-test: `WfOptDeclAttr.align`, `WfOptDeclAttr.flags`, `WfOptDeclAttr.section_len`,
  `WfOptDeclAttr.section_off`, `WfOptDeclAttr.target_len`, `WfOptDeclAttr.target_off`, `WfOptFieldMeta.align`, `WfOptFieldMeta.attr_flags`,
  `WfOptFieldMeta.pad0`, `WfOptFnSig.pad0`, `WfOptIdentMeta.attr_idx`, `WfOptIdentMeta.latest_name_log`, `WfOptLineSpan.rel_tok`,
  `WfOptLineSpan.src_off`, `WfOptNameLog.before`, `WfOptNameLog.bind`, `WfOptNameLog.ex`, `WfOptNameLog.id`, `WfOptNameLog.opt_ty`,
  `WfOptNameLog.proto`, `WfOptNameLog.tag`, `WfOptNameLog.under`, `WfOptStructMeta.align`, `WfOptStructMeta.attr_flags`,
  `WfOptStructMeta.fields_captured`, `WfOptStructMeta.is_packed`, `WfOptStructMeta.is_union`, `WfOptStructMeta.tag_id`, `WfOptStructMeta.tbaa_class`,
  `WfOptType.pad1`
- c_wavefront_opt.h, used by capture b1 in opt b1-test: `WfOptFieldMeta.opt_ty`, `WfOptFnSig.is_kr`, `WfOptFnSig.is_variadic`, `WfOptFnSig.nparams`,
  `WfOptFnSig.param_off`, `WfOptFnSig.ret_ty`, `WfOptIdentMeta.attr_flags`, `WfOptIdentMeta.opt_ty`, `WfOptStructMeta.opt_ty`, `WfOptType.align`,
  `WfOptType.aux`, `WfOptType.const_cache`, `WfOptType.flags`, `WfOptType.kind`, `WfOptType.meta_flags`, `WfOptType.ptr_cache`, `WfOptType.quals`,
  `WfOptType.target`, `WfOptType.tbaa_class`
- c_wavefront_opt.h, used by opt in opt b1-test: `WfOptCaptureStats.attr_count`, `WfOptCaptureStats.capture_total_bytes`,
  `WfOptCaptureStats.fallback_fns`, `WfOptCaptureStats.fallback_refs_total`, `WfOptCaptureStats.fn_sig_count`, `WfOptCaptureStats.name_log_entries`,
  `WfOptCaptureStats.tok_bytes_used`, `WfOptCaptureStats.type_count`, `WfOptCfg.capture_only`
- c_wavefront_opt.h, used by capture opt_cli in opt b1-test: `WfOptCfg.bisect_active`, `WfOptCfg.bisect_hi`, `WfOptCfg.bisect_lo`,
  `WfOptCfg.debug_info`, `WfOptCfg.isa_off`, `WfOptCfg.isa_on`, `WfOptCfg.pie`, `WfOptCfg.strict_aliasing_explicit`
- c_wavefront_opt.h, used by capture opt in opt b1-test: `WfOptCaptureStats.captured_body_toks`, `WfOptCaptureStats.captured_deferred_fns`,
  `WfOptCaptureStats.captured_fns`, `WfOptCaptureStats.captured_line_spans`, `WfOptCaptureStats.captured_params`, `WfOptCaptureStats.name_swaps`
- c_wavefront_opt.h, used by capture opt_cli entry in opt b1-test: `WfOptCfg.arch`, `WfOptCfg.fp_contract`, `WfOptCfg.pic`
- c_wavefront_opt.h, used by opt_cli entry in opt b1-test: `WfOptCfg.capture_stats`, `WfOptCfg.opt_list`, `WfOptCfg.record_path`
- c_wavefront_opt.h, used by b1 opt_cli in opt b1-test: `WfOptCfg.inline_hinted`, `WfOptCfg.wrapv`
- c_wavefront_opt.h, used by capture b1 codegen opt_cli in opt b1-test: `WfOptCfg.no_inline`
- c_wavefront_opt.h, used by capture b1 opt_cli in opt b1-test: `WfOptCfg.strict_aliasing`
- c_wavefront_opt.h, used by codegen opt opt_cli in opt b1-test: `WfOptCfg.opt_strict`
- c_wavefront_opt.h, used by codegen opt_cli in opt b1-test: `WfOptCfg.opt_verify`
- c_wavefront_opt.h, used by lower unit capture b1 codegen in opt b1-test: `WfOptCfg.isa_mask`
- c_wavefront_opt.h, used by opt opt_cli in opt b1-test: `WfOptCfg.opt_report`
- c_wavefront_opt.h, used by pp lower unit preamble capture b1 codegen opt in opt b1-test: `WfOptCtx.cfg`
- c_wavefront_opt.h, used by pp unit preamble capture opt_cli entry in opt b1-test: `WfOptCfg.opt_active`
- c_wavefront_opt.h, used by preamble capture opt_cli entry in opt b1-test: `WfOptCfg.force_capture`
- c_wavefront_opt.h, used by unit capture b1 opt_cli entry in opt b1-test: `WfOptCfg.fast_math`
- c_wavefront_opt.h, used by unit capture opt_cli in opt b1-test: `WfOptCfg.no_math_errno`
- c_wavefront_opt.h, used by unit preamble capture b1 codegen opt_cli entry in opt b1-test: `WfOptCfg.opt_level`

### opt_state: enumerators

- c_wavefront_opt.h, used by capture b1 in opt b1-test: `WF_OPT_TY_ARRAY`, `WF_OPT_TY_BOOL`, `WF_OPT_TY_CHAR`, `WF_OPT_TY_COMPLEX_LDOUBLE`,
  `WF_OPT_TY_DOUBLE`, `WF_OPT_TY_FLOAT`, `WF_OPT_TY_FUNC`, `WF_OPT_TY_INT`, `WF_OPT_TY_INT128`, `WF_OPT_TY_LDOUBLE`, `WF_OPT_TY_LLONG`,
  `WF_OPT_TY_LONG`, `WF_OPT_TY_POINTER`, `WF_OPT_TY_SCHAR`, `WF_OPT_TY_SHORT`, `WF_OPT_TY_UCHAR`, `WF_OPT_TY_UINT`, `WF_OPT_TY_UINT128`,
  `WF_OPT_TY_ULLONG`, `WF_OPT_TY_ULONG`, `WF_OPT_TY_USHORT`, `WF_OPT_TY_VECTOR`, `WF_OPT_TY_VOID`
- c_wavefront_opt.h, used by capture opt_cli in opt b1-test: `WF_OPT_ARCH_NATIVE`, `WF_OPT_ARCH_V2`, `WF_OPT_ARCH_V3`, `WF_OPT_ARCH_V4`,
  `WF_OPT_ARCH_ZNVER5`, `WF_OPT_OS`, `WF_OPT_OZ`
- c_wavefront_opt.h, used by capture in opt b1-test: `WF_OPT_TY_COMPLEX_DOUBLE`, `WF_OPT_TY_COMPLEX_FLOAT`, `WF_OPT_TY_ENUM`, `WF_OPT_TY_INVALID`,
  `WF_OPT_TY_STRUCT`, `WF_OPT_TY_UNION`
- c_wavefront_opt.h, used by capture b1 opt_cli in opt b1-test: `WF_OPT_FP_CONTRACT_FAST`, `WF_OPT_FP_CONTRACT_OFF`, `WF_OPT_O2`, `WF_OPT_O3`
- c_wavefront_opt.h, used by capture opt_cli entry in opt b1-test: `WF_OPT_ARCH_X86_64`, `WF_OPT_FP_CONTRACT_ON`
- c_wavefront_opt.h, used by opt_cli in opt b1-test: `WF_OPT_O1`, `WF_OPT_OG`
- c_wavefront_opt.h, used by preamble capture b1 codegen opt_cli entry in opt b1-test: `WF_OPT_O0`

### opt_state: macros

- c_wavefront_opt.h, used by capture in opt b1-test: `BUSTER_WF_OPT_ATTR_ALIGNED`, `BUSTER_WF_OPT_ATTR_ALWAYS_INLINE`, `BUSTER_WF_OPT_ATTR_CONST`,
  `BUSTER_WF_OPT_ATTR_CONSTRUCTOR`, `BUSTER_WF_OPT_ATTR_DESTRUCTOR`, `BUSTER_WF_OPT_ATTR_EXTERN`, `BUSTER_WF_OPT_ATTR_GNU_INLINE`,
  `BUSTER_WF_OPT_ATTR_HOT`, `BUSTER_WF_OPT_ATTR_INLINE`, `BUSTER_WF_OPT_ATTR_MAY_ALIAS`, `BUSTER_WF_OPT_ATTR_NORETURN`, `BUSTER_WF_OPT_ATTR_PACKED`,
  `BUSTER_WF_OPT_ATTR_PURE`, `BUSTER_WF_OPT_ATTR_SECTION`, `BUSTER_WF_OPT_ATTR_STATIC`, `BUSTER_WF_OPT_ATTR_TLS`, `BUSTER_WF_OPT_ATTR_USED`,
  `BUSTER_WF_OPT_ATTR_WEAK`, `BUSTER_WF_OPT_FN_USED`, `BUSTER_WF_OPT_MAX_ATTRS`, `BUSTER_WF_OPT_MAX_FALLBACK_REFS`, `BUSTER_WF_OPT_MAX_FNS`,
  `BUSTER_WF_OPT_MAX_FN_SIGS`, `BUSTER_WF_OPT_MAX_LINE_SPANS`, `BUSTER_WF_OPT_MAX_NAME_LOG`, `BUSTER_WF_OPT_MAX_PARAMS`,
  `BUSTER_WF_OPT_MAX_SIG_PARAMS`, `BUSTER_WF_OPT_MAX_STR_POOL`, `BUSTER_WF_OPT_MAX_TYPES`, `BUSTER_WF_OPT_NAME_TOKENS`,
  `BUSTER_WF_OPT_STDC_CX_LIMITED`, `BUSTER_WF_OPT_STDC_FENV_ACCESS`, `BUSTER_WF_OPT_STDC_FP_CONTRACT`, `BUSTER_WF_OPT_STDC_VAL_DEFAULT`,
  `BUSTER_WF_OPT_STDC_VAL_OFF`, `BUSTER_WF_OPT_STDC_VAL_ON`, `BUSTER_WF_OPT_TF_DECAYED_PARAM`, `BUSTER_WF_OPT_TF_MAY_ALIAS`,
  `BUSTER_WF_OPT_TF_PACKED`, `BUSTER_WF_OPT_TF_STATIC_EXTENT`, `BUSTER_WF_OPT_TF_VARIADIC`, `BUSTER_WF_OPT_TOK_CAP_DEFAULT`,
  `BUSTER_WF_OPT_TYPE_HASH_CAP`, `BUSTER_WF_OPT_TYPE_HASH_INIT`, `BUSTER_WF_TBAA_BOOL`, `BUSTER_WF_TBAA_COMPLEX_DOUBLE`,
  `BUSTER_WF_TBAA_COMPLEX_FLOAT`, `BUSTER_WF_TBAA_COMPLEX_LDOUBLE`, `BUSTER_WF_TBAA_DOUBLE`, `BUSTER_WF_TBAA_FLOAT`, `BUSTER_WF_TBAA_INT`,
  `BUSTER_WF_TBAA_INT128`, `BUSTER_WF_TBAA_LDOUBLE`, `BUSTER_WF_TBAA_LLONG`, `BUSTER_WF_TBAA_LONG`, `BUSTER_WF_TBAA_RECORD_BASE`,
  `BUSTER_WF_TBAA_SHORT`, `BUSTER_WF_TBAA_VECTOR`
- c_wavefront_opt.h, used by capture b1 in opt b1-test: `BUSTER_WF_OPT_ATTR_COLD`, `BUSTER_WF_OPT_ATTR_NOINLINE`, `BUSTER_WF_OPT_ATTR_RETURNS_TWICE`,
  `BUSTER_WF_OPT_ATTR_TARGET`, `BUSTER_WF_OPT_FN_INLINE`, `BUSTER_WF_OPT_Q_ATOMIC`, `BUSTER_WF_OPT_Q_CONST`, `BUSTER_WF_OPT_Q_RESTRICT`,
  `BUSTER_WF_OPT_Q_VOLATILE`, `BUSTER_WF_TBAA_POINTER`, `BUSTER_WF_TBAA_UNIVERSAL`
- c_wavefront_opt.h, used by capture b1 opt in opt b1-test: `BUSTER_WF_OPT_FN_KEEP`, `BUSTER_WF_OPT_FN_STATIC`
- c_wavefront_opt.h, used by lower capture b1 in opt b1-test: `BUSTER_WF_OPT_FN_OLD_STYLE`, `BUSTER_WF_OPT_FN_VARIADIC`
- c_wavefront_opt.h, used by lower capture b1 codegen in opt b1-test: `BUSTER_WF_OPT_FN_PARAMS_LAZY`, `BUSTER_WF_OPT_FN_WEAK`
- c_wavefront_opt.h, used by opt opt_cli in opt b1-test: `BUSTER_WF_OPT_FN_EMITTED`, `BUSTER_WF_OPT_FN_FELL_BACK_O0`
- c_wavefront_opt.h, used by b1 in opt b1-test: `BUSTER_WF_OPT_TF_RETURNS_VOID`
- c_wavefront_opt.h, used by capture b1 codegen opt in opt b1-test: `BUSTER_WF_OPT_FN_OPT_ELIGIBLE`
- c_wavefront_opt.h, used by codegen opt opt_cli in opt b1-test: `BUSTER_WF_OPT_FN_VERIFIED`
- c_wavefront_opt.h, used by lower capture in opt b1-test: `BUSTER_WF_PRAGMA_OPT_STDC_BIT`
- c_wavefront_opt.h, used by lower capture b1 codegen opt in opt b1-test: `BUSTER_WF_OPT_FN_C99_INLINE`
- c_wavefront_opt.h, used by lower capture b1 opt in opt b1-test: `BUSTER_WF_OPT_FN_DEFERRED_INLINE`
- c_wavefront_opt.h, used by lower capture codegen opt in opt b1-test: `BUSTER_WF_OPT_NAMES_END`
- c_wavefront_opt.h, used by opt in opt b1-test: `BUSTER_WF_OPT_FN_NO_EXTDEF`

## cxx_token

200 enumerators.

### cxx_token: enumerators

- cxx_token.h, used by cxx_words in cxx: `CXX_TOK_ALIGNOF`, `CXX_TOK_BFLOAT16`, `CXX_TOK_BIT_CAST`, `CXX_TOK_BOOL`, `CXX_TOK_BREAK`, `CXX_TOK_CASE`,
  `CXX_TOK_CHAR16`, `CXX_TOK_CHAR32`, `CXX_TOK_CHAR8`, `CXX_TOK_CHOOSE_EXPR`, `CXX_TOK_CONTINUE`, `CXX_TOK_CONVERTVECTOR`, `CXX_TOK_CO_RETURN`,
  `CXX_TOK_CO_YIELD`, `CXX_TOK_DO`, `CXX_TOK_DOUBLE`, `CXX_TOK_ELSE`, `CXX_TOK_FLOAT128`, `CXX_TOK_FLOAT16`, `CXX_TOK_FOR`, `CXX_TOK_FUNCTION_NAME`,
  `CXX_TOK_GENERIC`, `CXX_TOK_GNU_NULL`, `CXX_TOK_GOTO`, `CXX_TOK_IF`, `CXX_TOK_IMAG`, `CXX_TOK_INT128`, `CXX_TOK_KW_CHAR`, `CXX_TOK_KW_FLOAT`,
  `CXX_TOK_KW_INT`, `CXX_TOK_LABEL`, `CXX_TOK_LONG`, `CXX_TOK_MUTABLE`, `CXX_TOK_NULLPTR`, `CXX_TOK_OFFSETOF`, `CXX_TOK_OTHER`, `CXX_TOK_OTHER_FLOAT`,
  `CXX_TOK_PRIVATE`, `CXX_TOK_PROTECTED`, `CXX_TOK_PUBLIC`, `CXX_TOK_REAL`, `CXX_TOK_RETURN`, `CXX_TOK_SHORT`, `CXX_TOK_SIGNED`, `CXX_TOK_SIZEOF`,
  `CXX_TOK_SOURCE_PLACE`, `CXX_TOK_SWITCH`, `CXX_TOK_THIS`, `CXX_TOK_THREAD_LOCAL`, `CXX_TOK_TYPEID`, `CXX_TOK_UNSIGNED`, `CXX_TOK_VA_ARG`,
  `CXX_TOK_WCHAR`, `CXX_TOK_WHILE`
- cxx_token.h, used by cxx_words cxx_index in cxx: `CXX_TOK_ASM`, `CXX_TOK_ATOMIC`, `CXX_TOK_AUTO`, `CXX_TOK_BITINT`, `CXX_TOK_CALL_CONVENTION`,
  `CXX_TOK_CATCH`, `CXX_TOK_CLASS`, `CXX_TOK_COMPLEX`, `CXX_TOK_CONCEPT`, `CXX_TOK_CONST`, `CXX_TOK_CONSTEVAL`, `CXX_TOK_CONSTEXPR`,
  `CXX_TOK_CONSTINIT`, `CXX_TOK_CONST_CAST`, `CXX_TOK_DECLTYPE`, `CXX_TOK_DEFAULT`, `CXX_TOK_DYNAMIC_CAST`, `CXX_TOK_ENUM`, `CXX_TOK_EXPLICIT`,
  `CXX_TOK_EXPORT`, `CXX_TOK_EXTENSION`, `CXX_TOK_EXTERN`, `CXX_TOK_FRIEND`, `CXX_TOK_INLINE`, `CXX_TOK_NAMESPACE`, `CXX_TOK_NOEXCEPT`,
  `CXX_TOK_NORETURN`, `CXX_TOK_NULLABILITY`, `CXX_TOK_OPERATOR`, `CXX_TOK_REGISTER`, `CXX_TOK_REINTERPRET_CAST`, `CXX_TOK_REQUIRES`,
  `CXX_TOK_RESTRICT`, `CXX_TOK_STATIC`, `CXX_TOK_STATIC_ASSERT`, `CXX_TOK_STATIC_CAST`, `CXX_TOK_STRUCT`, `CXX_TOK_TEMPLATE`, `CXX_TOK_THROW`,
  `CXX_TOK_TRY`, `CXX_TOK_TYPEDEF`, `CXX_TOK_TYPENAME`, `CXX_TOK_TYPEOF`, `CXX_TOK_UNION`, `CXX_TOK_USING`, `CXX_TOK_VIRTUAL`, `CXX_TOK_VOID`,
  `CXX_TOK_VOLATILE`
- cxx_token.h, used by cxx_print in cxx: `CXX_TOK_ADD_ASSIGN`, `CXX_TOK_DEC`, `CXX_TOK_DIV_ASSIGN`, `CXX_TOK_DOT`, `CXX_TOK_EQ`, `CXX_TOK_FLOAT`,
  `CXX_TOK_GE`, `CXX_TOK_INT64`, `CXX_TOK_KW_FIRST`, `CXX_TOK_LE`, `CXX_TOK_MINUS`, `CXX_TOK_MOD_ASSIGN`, `CXX_TOK_MUL_ASSIGN`, `CXX_TOK_PERCENT`,
  `CXX_TOK_PLUS`, `CXX_TOK_QUESTION`, `CXX_TOK_SHL`, `CXX_TOK_SHL_ASSIGN`, `CXX_TOK_SHR_ASSIGN`, `CXX_TOK_SLASH`, `CXX_TOK_SUB_ASSIGN`
- cxx_token.h, used by cxx_index cxx_print in cxx: `CXX_TOK_ARROW`, `CXX_TOK_ASSIGN`, `CXX_TOK_COLON`, `CXX_TOK_COMMA`, `CXX_TOK_GT`,
  `CXX_TOK_LBRACE`, `CXX_TOK_LBRACKET`, `CXX_TOK_LT`, `CXX_TOK_OUTER_LBRACE`, `CXX_TOK_OUTER_RBRACE`, `CXX_TOK_RBRACE`, `CXX_TOK_RPAREN`,
  `CXX_TOK_SEMI`, `CXX_TOK_SHR`
- cxx_token.h, used by cxx_tape cxx_index cxx_print in cxx: `CXX_TOK_ARROW_STAR`, `CXX_TOK_ELLIPSIS`, `CXX_TOK_INC`, `CXX_TOK_INT`, `CXX_TOK_LPAREN`,
  `CXX_TOK_NUMBER`, `CXX_TOK_PRAGMA`, `CXX_TOK_RBRACKET`, `CXX_TOK_SCOPE`, `CXX_TOK_SPACESHIP`, `CXX_TOK_STAR`, `CXX_TOK_STRING`
- cxx_token.h, used by cxx_words cxx_text cxx_tape in cxx: `CXX_TOK_ALT_AND`, `CXX_TOK_ALT_AND_ASSIGN`, `CXX_TOK_ALT_COMPL`, `CXX_TOK_ALT_LAND`,
  `CXX_TOK_ALT_LNOT`, `CXX_TOK_ALT_LOR`, `CXX_TOK_ALT_NE`, `CXX_TOK_ALT_OR`, `CXX_TOK_ALT_OR_ASSIGN`, `CXX_TOK_ALT_XOR`, `CXX_TOK_ALT_XOR_ASSIGN`
- cxx_token.h, used by cxx_text in cxx: `CXX_DIALECT_11`, `CXX_DIALECT_14`, `CXX_DIALECT_23`, `CXX_DIALECT_26`, `CXX_DIALECT_GNU11`,
  `CXX_DIALECT_GNU14`, `CXX_DIALECT_GNU20`, `CXX_DIALECT_GNU23`, `CXX_DIALECT_GNU26`, `CXX_TOK_ALT_LAST`
- cxx_token.h, used by cxx_text cxx_tape cxx_print in cxx: `CXX_TOK_AND_ASSIGN`, `CXX_TOK_LNOT`, `CXX_TOK_NE`, `CXX_TOK_OR`, `CXX_TOK_OR_ASSIGN`,
  `CXX_TOK_XOR`, `CXX_TOK_XOR_ASSIGN`
- cxx_token.h, used by cxx_text cxx_tape cxx_index cxx_print in cxx: `CXX_TOK_AND`, `CXX_TOK_COMPL`, `CXX_TOK_LAND`, `CXX_TOK_LOR`, `CXX_TOK_NAME`
- cxx_token.h, used by cxx_words cxx_index cxx_print in cxx: `CXX_TOK_ALIGNAS`, `CXX_TOK_ATTRIBUTE`, `CXX_TOK_CO_AWAIT`, `CXX_TOK_DELETE`,
  `CXX_TOK_NEW`
- cxx_token.h, used by cxx_tape cxx_print in cxx: `CXX_TOK_CHAR`, `CXX_TOK_CHAR_SPELLED`, `CXX_TOK_DOT_STAR`
- cxx_token.h, used by cxx_text cxx_tape in cxx: `CXX_DIALECT_20`, `CXX_TOK_ALT_FIRST`
- cxx_token.h, used by cxx_words cxx_tape cxx_index in cxx: `CXX_TOK_TRAIT`, `CXX_TOK_TRANSFORM`
- cxx_token.h, used by cxx_words pp cxx_text in cxx: `CXX_TOK_FALSE`, `CXX_TOK_TRUE`
- cxx_token.h, used by cxx_index in cxx: `CXX_TOK_END`
- cxx_token.h, used by cxx_text entry in cxx: `CXX_DIALECT_GNU17`
- cxx_token.h, used by engine in cxx: `CXX_TOK_KW_LAST`
- cxx_token.h, used by scan cxx_text in cxx: `CXX_DIALECT_17`

## cxx_words

3 fields, 1 macro, 1 table.

### cxx_words: fields

- cxx_words.h, used by cxx_text in cxx: `CxxWord.dialects`, `CxxWord.kind`, `CxxWord.text`

### cxx_words: macros

- cxx_words.h, used by cxx_state intern cxx_text in cxx: `BUSTER_CXX_WORD_COUNT`

### cxx_words: tables

- cxx_words.h, used by cxx_text in cxx: `cxx_words`

## cxx_state

8 types, 17 fields, 15 enumerators, 20 macros.

### cxx_state: types

- cxx.h, used by cxx_index in cxx: `CxxScope`, `CxxUse`
- cxx.h, used by cxx_names in cxx: `CxxNameBucket`
- cxx.h, used by cxx_names cxx_index cxx_print in cxx: `CxxDecl`
- cxx.h, used by cxx_names cxx_tape cxx_index in cxx: `CxxSpan`
- cxx.h, used by cxx_print in cxx: `CxxTape`
- cxx.h, used by engine cxx_names cxx_tape cxx_index cxx_print in cxx: `CxxUnit`
- cxx.h, used by intern lex in cxx: `CxxRun`

### cxx_state: fields

- cxx.h, used by cxx_index cxx_print in cxx: `CxxDecl.flags`, `CxxDecl.kind`, `CxxDecl.token`, `CxxScope.name`, `CxxScope.parent`
- cxx.h, used by cxx_index in cxx: `CxxScope.target`, `CxxScope.uses`, `CxxUse.next`, `CxxUse.scope`
- cxx.h, used by cxx_names in cxx: `CxxNameBucket.rows`, `CxxNameBucket.tags`
- cxx.h, used by cxx_names cxx_index cxx_print in cxx: `CxxDecl.name`, `CxxDecl.scope`
- cxx.h, used by cxx_text cli in cxx: `CxxUnit.no_exceptions`, `CxxUnit.no_rtti`
- cxx.h, used by cxx_names cxx_index in cxx: `CxxDecl.next`
- cxx.h, used by pp cli in cxx: `CxxUnit.no_library_dirs`

### cxx_state: enumerators

- cxx.h, used by cxx_index in cxx: `CXX_DECL_ASM`, `CXX_DECL_BINDING`, `CXX_DECL_CLASS`, `CXX_DECL_CONCEPT`, `CXX_DECL_DIRECTIVE`, `CXX_DECL_ENUM`,
  `CXX_DECL_ENUMERATOR`, `CXX_DECL_FUNCTION`, `CXX_DECL_GUIDE`, `CXX_DECL_NAMESPACE`, `CXX_DECL_NAMESPACE_ALIAS`, `CXX_DECL_USING`,
  `CXX_DECL_VARIABLE`
- cxx.h, used by cxx_index cxx_print in cxx: `CXX_DECL_TYPE`
- cxx.h, used by cxx_print in cxx: `CXX_DECL_KINDS`

### cxx_state: macros

- cxx.h, used by cxx_index cxx_print in cxx: `BUSTER_CXX_DECL_DEFINED`, `BUSTER_CXX_DECL_INSTANCE`, `BUSTER_CXX_DECL_MEMBER`,
  `BUSTER_CXX_DECL_SPECIAL`, `BUSTER_CXX_DECL_TEMPLATE`, `BUSTER_CXX_NAME_ARRAY`, `BUSTER_CXX_NAME_CONVERSION`, `BUSTER_CXX_NAME_DESTRUCTOR`,
  `BUSTER_CXX_NAME_LITERAL`, `BUSTER_CXX_NAME_NONE`, `BUSTER_CXX_NAME_OPERATOR`
- cxx.h, used by cxx_index in cxx: `BUSTER_CXX_DECL_EXTERN`, `BUSTER_CXX_DECL_INLINE`, `BUSTER_CXX_DECL_STATIC`
- cxx.h, used by pp cxx_text in cxx: `BUSTER_CXX_DYNAMIC_FILE_NAME`, `BUSTER_CXX_DYNAMIC_INCLUDE_LEVEL`, `BUSTER_CXX_IF_WORD_BYTES`
- cxx.h, used by cxx_names cxx_index in cxx: `BUSTER_CXX_SPANS`
- cxx.h, used by lex in cxx: `BUSTER_CXX_MAX_RUNS`
- cxx.h, used by pp in cxx: `BUSTER_CXX_DYNAMIC_TIMESTAMP`

## number

13 functions, 13 inline functions, 6 types, 4 fields, 13 enumerators, 1 macro.

### number: functions

- c_wavefront_number.c, used by constant interp in cc opt cxx wf b1-test b2-test: `wf_real_binary`, `wf_real_compare`, `wf_real_negate`
- c_wavefront_number.c, used by constant in cc opt cxx wf b1-test: `wf_real_complex_div`, `wf_real_complex_mul`
- c_wavefront_number.c, used by constant interp b2_interp in cc opt cxx wf b1-test b2-test: `wf_real_convert`, `wf_real_to_int`
- c_wavefront_number.c, used by lower in cc opt cxx wf b1-test: `wf_real_constant`, `wf_real_store`
- c_wavefront_number.c, used by constant lower interp b2_interp in cc opt cxx wf b1-test b2-test: `wf_real_from_int`
- c_wavefront_number.c, used by interp in b1-test b2-test: `wf_real_fma`
- c_wavefront_number.c, used by numeral in cc opt cxx wf b1-test: `wf_real_parse`
- c_wavefront_number.c, used by pp in cc opt cxx wf b1-test: `wf_real_spell_f80`

### number: inline functions

- c_wavefront_constant.c, used by constant in cc opt cxx wf b1-test: `wf_real_is_finite`, `wf_real_is_nan`, `wf_real_is_zero`
- c_wavefront_constant.c, used by constant lower in cc opt cxx wf b1-test: `wf_real_zero`
- c_wavefront_constant.c, used by lower in cc opt cxx wf b1-test: `wf_real_sign`
- c_wavefront_number.c, used by constant lower in cc opt cxx wf b1-test: `wf_real_from_bits`
- c_wavefront_number.c, used by lower in cc opt cxx wf b1-test: `wf_real_bits`
- c_wavefront_number.h, used by interp in b1-test b2-test: `wf_f80_is_nan`, `wf_f80_to_f64`
- c_wavefront_number.h, used by b1 in opt b1-test: `wf_f80_from_f64`
- c_wavefront_number.h, used by b2_interp in b1-test b2-test: `wf_f80_neg`
- c_wavefront_number.h, used by numeral interp b1 in cc opt cxx wf b1-test b2-test: `wf_ldouble_split`
- c_wavefront_number.h, used by numeral interp b2_interp in cc opt cxx wf b1-test b2-test: `wf_ldouble_join`

### number: types

- c_wavefront_number.h, used by constant in cc opt cxx wf b1-test: `WfRealOrder`
- c_wavefront_number.h, used by constant interp in cc opt cxx wf b1-test b2-test: `WfRealOp`
- c_wavefront_number.h, used by constant lower interp b2_interp in cc opt cxx wf b1-test b2-test: `WfReal`
- c_wavefront_number.h, used by numeral interp b2_interp b1 in cc opt cxx wf b1-test b2-test: `WfF80`
- c_wavefront_number.h, used by numeral pp lower in cc opt cxx wf b1-test: `WfF128`
- c_wavefront_number.h, used by type constant lower interp in cc opt cxx wf b1-test b2-test: `WfRealFormat`

### number: fields

- c_wavefront_number.h, used by numeral interp b2_interp in cc opt cxx wf b1-test b2-test: `WfReal.f64`, `WfReal.f80`
- c_wavefront_number.h, used by numeral b2_interp in cc opt cxx wf b1-test b2-test: `WfReal.f32`
- c_wavefront_number.h, used by numeral constant in cc opt cxx wf b1-test: `WfReal.f128`

### number: enumerators

- c_wavefront_number.c, used by lower in cc opt cxx wf b1-test: `WF_SOFT_INFINITE`
- c_wavefront_number.h, used by constant interp b2_interp in cc opt cxx wf b1-test b2-test: `WF_REAL_ADD`, `WF_REAL_DIV`, `WF_REAL_MUL`, `WF_REAL_SUB`
- c_wavefront_number.h, used by constant interp in cc opt cxx wf b1-test b2-test: `WF_REAL_EQUAL`, `WF_REAL_GREATER`, `WF_REAL_LESS`
- c_wavefront_number.h, used by type numeral lower interp in cc opt cxx wf b1-test b2-test: `WF_REAL_F32`, `WF_REAL_F64`, `WF_REAL_F80`
- c_wavefront_number.h, used by interp in b1-test b2-test: `WF_REAL_UNORDERED`
- c_wavefront_number.h, used by type numeral lower in cc opt cxx wf b1-test: `WF_REAL_F128`

### number: macros

- c_wavefront_number.h, used by pp in cc opt cxx wf b1-test: `BUSTER_WF_REAL_SPELL_F80_MAX`

## engine

3 functions, 15 inline functions, 50 types, 627 fields, 281 enumerators, 173 macros.

### engine: functions

- c_wavefront.c, used by type intern object encode pp lower in cc opt cxx wf b1-test: `wf_grow_alloc_cold`
- c_wavefront_base.h, used by intern object pp lower unit in cc opt cxx wf b1-test: `wf_fail_named_cold`
- c_wavefront_base.h, used by type numeral scan intern object encode pp lex lower unit capture b1 codegen opt cxx_text cxx_names cxx_tape cxx_index in
  cc opt cxx wf b1-test: `wf_fail_cold`

### engine: inline functions

- c_wavefront_base.h, used by lower in cc opt cxx wf b1-test: `wf_copy_small_9_128`, `wf_store_u64_le8`, `wf_trace_ev`
- c_wavefront_base.h, used by object encode lower unit preamble in cc opt cxx wf b1-test: `wf_perf_pop`, `wf_perf_push`
- c_wavefront_base.h, used by pp in cc opt cxx wf b1-test: `wf_copy_small_16`, `wf_pp_mac_arity`
- c_wavefront_base.h, used by unit in cc opt cxx wf b1-test: `wf_slab_destroy`, `wf_slab_init_ex`
- c_wavefront_base.h, used by intern encode unit in cc opt cxx wf b1-test: `wf_slab_alloc`
- c_wavefront_base.h, used by lex in cc opt cxx wf b1-test: `wf_census_dir`
- c_wavefront_base.h, used by lower in wf: `wf_census_skip`
- c_wavefront_base.h, used by lower b1 in cc opt cxx wf b1-test: `wf_bitfield_part_log2`
- c_wavefront_base.h, used by pp unit in cc opt cxx wf b1-test: `wf_census_mac_stop`
- c_wavefront_base.h, used by unit preamble in cc opt cxx wf b1-test: `wf_reset_dead_code`

### engine: types

- c_wavefront_always_inline.c, used by lower in cc opt cxx wf b1-test: `WfAlwaysInlineFn`
- c_wavefront_always_inline.c, used by lower unit in cc opt cxx wf b1-test: `WfAlwaysInline`
- c_wavefront_base.h, used by lower in cc opt cxx wf b1-test: `WfCleanup`, `WfDeadMark`, `WfGotoLabel`, `WfInitRep`, `WfLateObject`, `WfPhraseMemo`,
  `WfSwitchFrame`, `WfSwitchKnown`
- c_wavefront_base.h, used by pp in cc opt cxx wf b1-test: `WfHdrCont`, `WfMacroSaved`, `WfPpStreamArgs`, `WfPreUndoUndef`
- c_wavefront_base.h, used by intern in cc opt cxx wf b1-test: `WfPreUndoBind`, `WfPreUndoU16`, `WfPreUndoU32`
- c_wavefront_base.h, used by lower b1 in cc opt cxx wf b1-test: `WfCtrlFrame`, `WfInitFrame`, `WfUndo`
- c_wavefront_base.h, used by unit in cc opt cxx wf b1-test: `WfFlatSoA`, `WfPredefSnap`, `WfSlab`
- c_wavefront_base.h, used by object lower preamble in cc opt cxx wf b1-test: `WfInitFn`, `WfSecObj`
- c_wavefront_base.h, used by preamble in cc opt cxx wf b1-test: `WfPrePool`, `WfPreScalars`
- c_wavefront_base.h, used by type in cc opt cxx wf b1-test: `WfPreUndoFnSig`, `WfPreUndoStruct`
- c_wavefront_base.h, used by cxx_text in cxx: `WfIncFrame`
- c_wavefront_base.h, used by encode in cc opt cxx wf b1-test: `WfRawReloc`
- c_wavefront_base.h, used by encode lower in cc opt cxx wf b1-test: `WfFnSymFixup`
- c_wavefront_base.h, used by intern pp unit preamble in cc opt cxx wf b1-test: `WfMacFast`
- c_wavefront_base.h, used by lower codegen in cc opt cxx wf b1-test: `WfObjMark`
- c_wavefront_base.h, used by lower unit in cc opt cxx wf b1-test: `WfInitSection`
- c_wavefront_base.h, used by object encode lower in cc opt cxx wf b1-test: `WfLabelDataFixup`
- c_wavefront_base.h, used by object lower in cc opt cxx wf b1-test: `WfSymAlias`
- c_wavefront_base.h, used by object lower unit preamble b1 codegen in cc opt cxx wf b1-test: `WfObjSym`
- c_wavefront_base.h, used by pp preamble cli in cc opt cxx wf b1-test: `WfDepExtra`
- c_wavefront_base.h, used by predefs lower unit preamble capture in cc opt cxx wf b1-test: `WfArrayInfo`
- c_wavefront_base.h, used by predefs pp unit preamble in cc opt cxx wf b1-test: `WfMacro`
- c_wavefront_base.h, used by type intern lower b1 in cc opt cxx wf b1-test: `WfTyEx`
- c_wavefront_base.h, used by type intern lower unit preamble trace capture b1 codegen opt in cc opt cxx wf b1-test: `WfBind`
- c_wavefront_base.h, used by type lower b1 in cc opt cxx wf b1-test: `WfTyExCode`
- c_wavefront_base.h, used by type lower trace b1 in cc opt cxx wf b1-test: `WfVal`
- c_wavefront_base.h, used by type predefs lower unit preamble capture in cc opt cxx wf b1-test: `WfStructInfo`
- c_wavefront_base.h, used by type unit preamble b1 in cc opt cxx wf b1-test: `WfFnSig`
- c_wavefront_base.h, used by unit capture b1 opt cxx_tape in cc opt cxx wf b1-test: `WfTile`
- c_wavefront_base.h, used by unit preamble capture b1 codegen opt cxx_text cxx_names cxx_tape cxx_index cxx_print cli opt_cli entry in cc opt cxx wf
  b1-test: `WfEngine`
- c_wavefront_pp.c, used by pp unit in cc opt cxx wf b1-test: `WfPpExpFrame`

### engine: fields

- c_wavefront_always_inline.c, used by lower in cc opt cxx wf b1-test: `WfAlwaysInline.active`, `WfAlwaysInline.call_tokens`,
  `WfAlwaysInline.def_count`, `WfAlwaysInline.def_names`, `WfAlwaysInline.defs`, `WfAlwaysInline.depth`, `WfAlwaysInline.fn_count`,
  `WfAlwaysInline.fn_name`, `WfAlwaysInline.fn_names`, `WfAlwaysInline.fn_tokens`, `WfAlwaysInline.fns`, `WfAlwaysInline.listed`,
  `WfAlwaysInline.param_ids`, `WfAlwaysInline.param_types`, `WfAlwaysInline.param_used`, `WfAlwaysInline.tag_expansions`, `WfAlwaysInline.unit`,
  `WfAlwaysInlineFn.def`, `WfAlwaysInlineFn.flags`, `WfAlwaysInlineFn.names`, `WfAlwaysInlineFn.nparams`, `WfAlwaysInlineFn.param_off`,
  `WfAlwaysInlineFn.return_at`
- c_wavefront_base.h, used by trace in wf: `WfCensus.call_arg_forms`, `WfCensus.call_by_arity`, `WfCensus.call_direct`, `WfCensus.call_indirect`,
  `WfCensus.call_sret`, `WfCensus.cfg_ev_cap`, `WfCensus.cfg_evs`, `WfCensus.cur_unit_name`, `WfCensus.fn_acyclic`, `WfCensus.fn_acyclic_leaf`,
  `WfCensus.fn_bwd_goto_no_struct_loop`, `WfCensus.fn_cfg_incomplete`, `WfCensus.fn_cfg_unresolved_ind`, `WfCensus.fn_irreducible_goto_duff`,
  `WfCensus.fn_leaf_explicit_only`, `WfCensus.fn_leaf_true`, `WfCensus.fn_len_hist`, `WfCensus.fn_locals_hist`, `WfCensus.fn_total_mops`,
  `WfCensus.fn_tsv_fp`, `WfCensus.fn_with_bwd_goto`, `WfCensus.fn_with_computed_goto`, `WfCensus.fn_with_fwd_goto`, `WfCensus.fn_with_struct_loop`,
  `WfCensus.funcs_total`, `WfCensus.idiom_atomic`, `WfCensus.idiom_case_range`, `WfCensus.idiom_comp_lit`, `WfCensus.idiom_computed_goto`,
  `WfCensus.idiom_goto`, `WfCensus.idiom_i128`, `WfCensus.idiom_inline_asm`, `WfCensus.idiom_ldouble`, `WfCensus.idiom_local_type`,
  `WfCensus.idiom_static_local`, `WfCensus.idiom_stmt_expr`, `WfCensus.idiom_switch`, `WfCensus.idiom_va_arg`, `WfCensus.idiom_vec`,
  `WfCensus.locals_frame`, `WfCensus.locals_home`, `WfCensus.locals_shadow`, `WfCensus.locals_total`, `WfCensus.memb_arrow`, `WfCensus.memb_dot`,
  `WfCensus.memb_off_disp32`, `WfCensus.memb_off_disp8`, `WfCensus.memb_off_zero`, `WfCensus.params_total`, `WfCensus.rec_by_ev`,
  `WfCensus.rec_by_forms`, `WfCensus.rec_by_tok_op`, `WfCensus.rec_by_ty`, `WfCensus.rec_cold`, `WfCensus.rec_total`, `WfCensus.stmt_all_toks`,
  `WfCensus.stmt_by_kind`, `WfCensus.stmt_le64_count`, `WfCensus.stmt_le64_toks`, `WfCensus.stmt_len_hist`, `WfPerfStages.active`,
  `WfPerfStages.cur_stage`, `WfPerfStages.fds`, `WfPerfStages.num_events`, `WfPerfStages.prev_enabled`, `WfPerfStages.prev_running`,
  `WfPerfStages.prev_val`, `WfPerfStages.stage_enabled`, `WfPerfStages.stage_running`, `WfPerfStages.stage_val`, `WfPerfStages.transitions`,
  `WfRecorder.cur_func_idx`, `WfRecorder.cur_unit`, `WfRecorder.ev_cap`, `WfRecorder.ev_count`, `WfRecorder.events`, `WfRecorder.f64_cap`,
  `WfRecorder.f64s`, `WfRecorder.field_cap`, `WfRecorder.field_count`, `WfRecorder.fields`, `WfRecorder.func_cap`, `WfRecorder.func_count`,
  `WfRecorder.funcs`, `WfRecorder.i64_cap`, `WfRecorder.i64s`, `WfRecorder.in_func`, `WfRecorder.max_ident_id`, `WfRecorder.struct_cap`,
  `WfRecorder.struct_count`, `WfRecorder.structs`, `WfRecorder.sym_cap`, `WfRecorder.sym_count`, `WfRecorder.syms`, `WfRecorder.tok_cap`,
  `WfRecorder.tok_count`, `WfRecorder.toks`
- c_wavefront_base.h, used by preamble in cc opt cxx wf b1-test: `WfEngine.last_pre_gen`, `WfPrePool.any_hoisted`, `WfPrePool.batch_first_sight`,
  `WfPrePool.batch_restored`, `WfPrePool.breaker_tripped`, `WfPrePool.breaker_trips`, `WfPrePool.captured`, `WfPrePool.config`,
  `WfPrePool.config_print`, `WfPrePool.entries`, `WfPrePool.entry_count`, `WfPrePool.far_source`, `WfPrePool.first_sight`, `WfPrePool.full`,
  `WfPrePool.generation`, `WfPrePool.no_block`, `WfPrePool.reason_count`, `WfPrePool.reason_hits`, `WfPrePool.reasons`, `WfPrePool.refused`,
  `WfPrePool.restored`, `WfPrePool.slots`, `WfPrePool.stale`, `WfPrePool.sticky_hits`, `WfPrePool.store`, `WfPrePool.store_used`,
  `WfPreScalars.arr_count`, `WfPreScalars.attr_weak_count`, `WfPreScalars.cond_active_cidx`, `WfPreScalars.cond_active_inc_depth`,
  `WfPreScalars.decl_alias_target_id`, `WfPreScalars.decl_attr_align`, `WfPreScalars.decl_is_gnu_inline`, `WfPreScalars.decl_is_inline`,
  `WfPreScalars.decl_is_packed`, `WfPreScalars.decl_is_tls`, `WfPreScalars.decl_is_weak`, `WfPreScalars.decl_vec_size`,
  `WfPreScalars.enum_const_count`, `WfPreScalars.f64_count`, `WfPreScalars.fn_align_count`, `WfPreScalars.fn_sig_count`,
  `WfPreScalars.fn_sig_ext_used`, `WfPreScalars.has_asm_renames`, `WfPreScalars.has_defines`, `WfPreScalars.has_macros`,
  `WfPreScalars.hdr_cache_count`, `WfPreScalars.hdr_vfs_po`, `WfPreScalars.hdr_vfs_seen`, `WfPreScalars.i64_count`, `WfPreScalars.init_fn_count`,
  `WfPreScalars.inl_data_used`, `WfPreScalars.inl_def_count`, `WfPreScalars.inl_param_used`, `WfPreScalars.inl_tok_used`,
  `WfPreScalars.keep_fn_count`, `WfPreScalars.last_ty_extra`, `WfPreScalars.lazy_proto_count`, `WfPreScalars.lazy_tok_used`,
  `WfPreScalars.local_sym_count`, `WfPreScalars.macro_count`, `WfPreScalars.memb_dirty_count`, `WfPreScalars.pp_bc_used`, `WfPreScalars.pp_counter`,
  `WfPreScalars.pp_flat_dep_used`, `WfPreScalars.pp_hs_used`, `WfPreScalars.pp_macro_gen`, `WfPreScalars.pp_param_used`,
  `WfPreScalars.pp_plan_dep_used`, `WfPreScalars.pp_tmpl_used`, `WfPreScalars.pp_tok_used`, `WfPreScalars.pragma_pack`, `WfPreScalars.pragma_pack_sp`,
  `WfPreScalars.pragma_pack_stk`, `WfPreScalars.pragma_visibility`, `WfPreScalars.pragma_visibility_sp`, `WfPreScalars.pragma_visibility_stk`,
  `WfPreScalars.sec_obj_count`, `WfPreScalars.struct_count`, `WfPreScalars.struct_field_count`, `WfPreScalars.sym_count`,
  `WfPreScalars.sym_dirty_count`, `WfPreScalars.tag_dirty_count`, `WfPreScalars.va_list_type`, `WfPreScalars.vec_type_count`,
  `WfPreSticky.hwm_asm_dirty`, `WfPreSticky.hwm_asm_str_top`, `WfPreSticky.hwm_bind_dirty`, `WfPreSticky.hwm_hdr_ang`,
  `WfPreSticky.hwm_ty_extra_dirty`, `WfPreSticky.saved_syms`, `WfTimings.io_read_ns`
- c_wavefront_base.h, used by unit in cc opt cxx wf b1-test: `WfEngine.dense_slab`, `WfEngine.grow_slab`, `WfEngine.hot_slab`,
  `WfEngine.out_cwd_eexist`, `WfEngine.small_unit`, `WfEngine.src_arena_map_sz`, `WfEngine.src_arena_raw`, `WfEngine.src_dir_next`,
  `WfEngine.unity_pop_stage`, `WfEngine.work_slab`, `WfPredefSnap.arr1`, `WfPredefSnap.base_file_ident_id`, `WfPredefSnap.cfg_hash`,
  `WfPredefSnap.counter_ident_id`, `WfPredefSnap.date_ident_id`, `WfPredefSnap.defined_ident_id`, `WfPredefSnap.f64_kind`, `WfPredefSnap.f64_ld_hi`,
  `WfPredefSnap.f64_pool`, `WfPredefSnap.file_ident_id`, `WfPredefSnap.has_attribute_id`, `WfPredefSnap.has_builtin_id`, `WfPredefSnap.has_defines`,
  `WfPredefSnap.has_extension_id`, `WfPredefSnap.has_feature_id`, `WfPredefSnap.has_include_id`, `WfPredefSnap.has_include_next_id`,
  `WfPredefSnap.has_macros`, `WfPredefSnap.i64_is_ll`, `WfPredefSnap.i64_pool`, `WfPredefSnap.i64_type`, `WfPredefSnap.ident_str_len`,
  `WfPredefSnap.ident_str_off`, `WfPredefSnap.line_ident_id`, `WfPredefSnap.mac_fast_id`, `WfPredefSnap.macro_ident_id`, `WfPredefSnap.main_ident_id`,
  `WfPredefSnap.nz_bind_cnt`, `WfPredefSnap.nz_bind_ids`, `WfPredefSnap.nz_bind_vals`, `WfPredefSnap.pp_macro_gen`, `WfPredefSnap.pp_param_ids`,
  `WfPredefSnap.pp_tok_data`, `WfPredefSnap.pp_tok_flags`, `WfPredefSnap.pp_tok_kind`, `WfPredefSnap.pp_tok_len`, `WfPredefSnap.str_pool`,
  `WfPredefSnap.str_pool_used`, `WfPredefSnap.struct1`, `WfPredefSnap.time_ident_id`, `WfPredefSnap.va_args_ident_id`, `WfPredefSnap.va_list_type`,
  `WfSlab.base`, `WfSlab.persistent_end`, `WfSlab.size`, `WfSlab.used`, `WfTimings.elf_write_ns`, `WfTimings.intern_ns`, `WfTimings.lex_ns`,
  `WfTimings.lower_ns`, `WfTimings.pp_ns`, `WfTimings.struct_ns`
- c_wavefront_base.h, used by lower in cc opt cxx wf b1-test: `WfDeadMark.flush_gen`, `WfDeadMark.fn_local_align`, `WfDeadMark.fn_next_slot`,
  `WfDeadMark.fn_peak_callee`, `WfDeadMark.label`, `WfDeadMark.label_data_fixup_count`, `WfDeadMark.last_mop`, `WfDeadMark.mop_count`,
  `WfDeadMark.obj`, `WfEngine.const_stack`, `WfEngine.const_waiting`, `WfEngine.dead`, `WfEngine.dead_mark`, `WfEngine.dead_name_cap`,
  `WfEngine.dead_name_count`, `WfEngine.dead_names`, `WfEngine.dead_names_first`, `WfEngine.fail_untyped`, `WfEngine.fn_dead_mops`,
  `WfEngine.late_objects`, `WfEngine.no_return_p`, `WfEngine.stmt_p`, `WfLateObject.align`, `WfLateObject.has_no_size`, `WfLateObject.name_id`,
  `WfObjMark.bss_align`, `WfObjMark.bss_used`, `WfObjMark.data_align`, `WfObjMark.data_reloc_count`, `WfObjMark.data_reloc_max_off`,
  `WfObjMark.data_used`, `WfObjMark.local_sym_count`, `WfObjMark.other_reloc_count`, `WfObjMark.other_reloc_max_off`, `WfObjMark.other_used`,
  `WfObjMark.raw_reloc_count`, `WfObjMark.realign_fn_count`, `WfObjMark.reloc_count`, `WfObjMark.rodata_align`, `WfObjMark.rodata_used`,
  `WfObjMark.sec_obj_count`, `WfObjMark.sym_count`, `WfObjMark.tbss_align`, `WfObjMark.tbss_used`, `WfObjMark.tdata_align`, `WfObjMark.tdata_used`,
  `WfObjMark.text_align`, `WfObjMark.text_used`, `WfObjMark.tls_reloc_count`, `WfSwitchKnown.body`, `WfSwitchKnown.known`, `WfSwitchKnown.placed`,
  `WfSwitchKnown.value`, `WfTile.body_pragmas`, `WfTimings.total_funcs`
- c_wavefront_base.h, used by unit preamble in cc opt cxx wf b1-test: `WfEngine.eof_unconsumed`, `WfEngine.pre_skip`, `WfEngine.snap_arenas_ptr`,
  `WfPrePool.map_raw`, `WfPrePool.map_sz`, `WfPrePool.scratch`, `WfPreSticky.sticky_bloom_adds`, `WfPredefSnap.binds`, `WfPredefSnap.defined_bloom`,
  `WfPredefSnap.f64_count`, `WfPredefSnap.i64_count`, `WfPredefSnap.ident_count`, `WfPredefSnap.is_defined_bits`, `WfPredefSnap.is_macro_bits`,
  `WfPredefSnap.mac_fast`, `WfPredefSnap.macro_count`, `WfPredefSnap.macro_def_hash`, `WfPredefSnap.macro_of_ident`, `WfPredefSnap.macros`,
  `WfPredefSnap.pp_param_used`, `WfPredefSnap.pp_tok_used`, `WfPredefSnap.valid`, `WfTile.buf1_data`, `WfTile.buf1_kind`, `WfTile.data_buf0`,
  `WfTile.kind_buf0`, `WfTile.tok_len_buf0`
- c_wavefront_base.h, used by pp in cc opt cxx wf b1-test: `WfFlatSoA.data`, `WfFlatSoA.flags`, `WfFlatSoA.hs_mask`, `WfFlatSoA.kind`,
  `WfFlatSoA.len`, `WfFlatSoA.pad`, `WfMacro.cached_gen`, `WfMacro.cached_has_flt`, `WfMacro.cached_mode`, `WfMacro.cached_need`,
  `WfMacro.cached_pad`, `WfMacro.const_int_val`, `WfMacro.dyn_kind`, `WfMacro.param_count`, `WfMacro.param_start`, `WfMacro.single_data`,
  `WfMacro.single_kind`, `WfMacro.single_len`, `WfMacro.tok_count`
- c_wavefront_base.h, used by pp unit in cc opt cxx wf b1-test: `WfEngine.is_unity`, `WfEngine.snap_dirty_id_cnt`, `WfEngine.snap_dirty_ids`,
  `WfEngine.snap_dirty_mid_cnt`, `WfEngine.snap_dirty_mids`, `WfEngine.snap_mac_dirty`, `WfEngine.src_dir_fd`, `WfEngine.src_dir_len`,
  `WfEngine.src_dir_path`, `WfEngine.src_map_limit`, `WfMacro.flags`, `WfMacro.ident_id`, `WfMacro.mac_kind`, `WfMacro.tok_start`
- c_wavefront_base.h, used by intern preamble in cc opt cxx wf b1-test: `WfPrePool.cap_id_bits`, `WfPreSticky.undo_asms`, `WfPreSticky.undo_binds`,
  `WfPreSticky.undo_protos`, `WfPreSticky.undo_syms`, `WfPreSticky.undo_tags`, `WfPreSticky.undo_ty_extras`, `WfPreUndoBind.id`, `WfPreUndoBind.old`,
  `WfPreUndoU16.id`, `WfPreUndoU16.old`, `WfPreUndoU32.id`, `WfPreUndoU32.old`
- c_wavefront_base.h, used by pp unit preamble in cc opt cxx wf b1-test: `WfEngine.batch_has_dyn_line_override`, `WfEngine.batch_ident_epoch`,
  `WfEngine.pre_capturing`, `WfEngine.pre_hwm_hdr`, `WfEngine.pre_hwm_macro`, `WfEngine.pre_mac_cache_dirty`, `WfEngine.pre_mac_dirty`,
  `WfEngine.snap_id_hwm`, `WfEngine.snap_mac_hwm`, `WfPreSticky.undo_undef_cnt`, `WfTile.alt_data`, `WfTile.alt_kind`
- c_wavefront_base.h, used by pp preamble in cc opt cxx wf b1-test: `WfPrePool.cap_touched_bloom`, `WfPrePool.hdr_tested_bloom`,
  `WfPreScalars.cond_ran_mask`, `WfPreSticky.hwm`, `WfPreSticky.sticky_f64_src_hwm`, `WfPreSticky.sticky_i64_src_hwm`, `WfPreSticky.sticky_src_hwm`,
  `WfPreSticky.undo_undefs`, `WfPreUndoUndef.id`, `WfPreUndoUndef.mf`, `WfPreUndoUndef.mid`
- c_wavefront_base.h, used by intern in cc opt cxx wf b1-test: `WfPreUndoBind.pad`, `WfPreUndoU16.pad`, `WfTile.intern_batch_off`,
  `WfTile.intern_int2_idxs`, `WfTile.intern_int3_idxs`, `WfTile.intern_int4p_idxs`, `WfTile.intern_l2_hash`, `WfTile.intern_l2_j`,
  `WfTile.intern_m_key`, `WfTile.intern_xlong_idxs`
- c_wavefront_base.h, used by lower in wf: `WfCensus.fs_fn_decl`, `WfCensus.fs_fn_def`, `WfCensus.fs_typedef_decl`, `WfCensus.fs_var_decl`,
  `WfCensus.fs_var_def`, `WfCensus.idiom_bf_assign`, `WfCensus.memb_bf_load`, `WfCensus.memb_bf_store`, `WfCensus.seed_skip`, `WfCensus.seeded_kind`
- c_wavefront_base.h, used by lower unit in cc opt cxx wf b1-test: `WfEngine.lazy_tile`, `WfEngine.stack_base`, `WfEngine.stack_room`,
  `WfEngine.unit_text_len`, `WfEngine.unit_text_start`, `WfEngine.walk_base`, `WfTile.comma_mask`, `WfTile.has_amp`, `WfTile.rparen_p0_mask`,
  `WfTile.top_end_mask`
- c_wavefront_base.h, used by intern unit preamble in cc opt cxx wf b1-test: `WfEngine.pre_hwm_lazy_proto`, `WfEngine.predef_snap`,
  `WfPreSticky.undo_asm_cnt`, `WfPreSticky.undo_bind_cnt`, `WfPreSticky.undo_proto_cnt`, `WfPreSticky.undo_sym_cnt`, `WfPreSticky.undo_tag_cnt`,
  `WfPreSticky.undo_ty_extra_cnt`
- c_wavefront_base.h, used by unit in wf: `WfCensus.fs_enum_const`, `WfCensus.fs_fn_used`, `WfCensus.fs_struct_def`, `WfCensus.fs_var_used`,
  `WfCensus.src_bytes`, `WfCensus.toks_expanded`, `WfCensus.toks_file_scope`, `WfCensus.units`
- c_wavefront_base.h, used by lower unit preamble in cc opt cxx wf b1-test: `WfEngine.late_object_count`, `WfEngine.pre_hwm_fn_sig`,
  `WfEngine.pre_hwm_inl`, `WfEngine.pre_hwm_sf`, `WfEngine.pre_hwm_struct`, `WfEngine.pre_inl_emitted_dirty`, `WfEngine.pre_mat_active_sid`
- c_wavefront_base.h, used by type preamble in cc opt cxx wf b1-test: `WfPreSticky.post_memb_slots`, `WfPreSticky.undo_fn_sigs`,
  `WfPreSticky.undo_structs`, `WfPreUndoFnSig.sig`, `WfPreUndoFnSig.sig_idx`, `WfPreUndoStruct.info`, `WfPreUndoStruct.sid`
- c_wavefront_base.h, used by intern unit in cc opt cxx wf b1-test: `WfPredefSnap.id_ht`, `WfTile.intern_id24_idxs`, `WfTile.intern_id8_idxs`,
  `WfTile.intern_int1_idxs`, `WfTimings.l1_hits`, `WfTimings.total_idents`
- c_wavefront_base.h, used by unit cli in cc opt cxx wf b1-test: `WfEngine.cli_includes`, `WfEngine.out_dir_eexist`, `WfEngine.out_dir_fd`,
  `WfEngine.out_dir_len`, `WfEngine.out_dir_next`, `WfEngine.out_dir_path`
- c_wavefront_base.h, used by unit trace in wf: `WfCensus.toks_func_body`, `WfEngine.perf_stages`, `WfRecorder.cur_f64_base`,
  `WfRecorder.cur_i64_base`, `WfRecorder.f64_count`, `WfRecorder.i64_count`
- c_wavefront_base.h, used by lower trace in wf: `WfCensus.cfg_ev_count`, `WfCensus.cfg_had_non_label`, `WfCensus.cfg_oom`,
  `WfCensus.cur_fn_explicit_calls`, `WfCensus.cur_fn_implicit_calls`
- c_wavefront_base.h, used by pp unit preamble cli in cc opt cxx wf b1-test: `WfEngine.inc_after_count`, `WfEngine.inc_dir_count`,
  `WfEngine.inc_dirs`, `WfEngine.inc_isystem_count`, `WfEngine.inc_quote_count`
- c_wavefront_base.h, used by pp unit preamble cxx_text cli in cc opt cxx wf b1-test: `WfEngine.cli_define_count`, `WfEngine.cli_defines`,
  `WfEngine.cli_undef_count`, `WfEngine.cli_undefs`
- c_wavefront_base.h, used by lower unit b1 in cc opt cxx wf b1-test: `WfTile.amp_mask`, `WfTile.rparen_mask`, `WfTile.semi_mask`
- c_wavefront_base.h, used by preamble entry in cc opt cxx wf b1-test: `WfEngine.batch_large`, `WfEngine.pre_pool_off`, `WfEngine.pre_trace`
- c_wavefront_base.h, used by type intern pp unit preamble in cc opt cxx wf b1-test: `WfEngine.pre_pool`, `WfEngine.pre_sticky_tainted`,
  `WfPrePool.sticky`
- c_wavefront_base.h, used by type unit preamble in cc opt cxx wf b1-test: `WfPreSticky.post_memb_cnt`, `WfPreSticky.undo_fn_sig_cnt`,
  `WfPreSticky.undo_struct_cnt`
- c_wavefront_base.h, used by encode lower in cc opt cxx wf b1-test: `WfEngine.last_mop`, `WfTimings.total_mops`
- c_wavefront_base.h, used by encode lower trace in wf: `WfCensus.cfg_in_func`, `WfCensus.cfg_mop_cursor`
- c_wavefront_base.h, used by intern pp unit capture in cc opt cxx wf b1-test: `WfTile.dyn_line_idx`, `WfTile.dyn_line_off`
- c_wavefront_base.h, used by lex in wf: `WfCensus.skip_group_bytes`, `WfCensus.skip_group_lines`
- c_wavefront_base.h, used by lower b1 in cc opt cxx wf b1-test: `WfEngine.tok_data`, `WfEngine.tok_kind`
- c_wavefront_base.h, used by lower unit trace b1 in cc opt cxx wf b1-test: `WfTile.brace_depth`, `WfTile.paren_depth`
- c_wavefront_base.h, used by object in wf: `WfCensus.data_reloc_indexed`, `WfCensus.data_reloc_scan`
- c_wavefront_base.h, used by pp in wf: `WfCensus.mac_stops`, `WfCensus.mac_toks_out`
- c_wavefront_base.h, used by pp lex unit preamble cxx_text in cc opt cxx wf b1-test: `WfEngine.cur_src_end`, `WfEngine.lex_pos`
- c_wavefront_base.h, used by pp unit entry in cc opt cxx wf b1-test: `WfEngine.hdr_compose`, `WfEngine.pipe_mode`
- c_wavefront_base.h, used by scan intern pp lex lower unit preamble trace capture b1 codegen opt cxx_tape in cc opt cxx wf b1-test: `WfTile.data`,
  `WfTile.kind`
- c_wavefront_base.h, used by encode lower in wf: `WfCensus.mop_sink`
- c_wavefront_base.h, used by intern encode unit in cc opt cxx wf b1-test: `WfEngine.slab`
- c_wavefront_base.h, used by intern lex in cc opt cxx wf b1-test: `WfTile.saw_char`
- c_wavefront_base.h, used by intern lower unit in cc opt cxx wf b1-test: `WfEngine.pipe_active`
- c_wavefront_base.h, used by intern object encode pp lex lower unit preamble in cc opt cxx wf b1-test: `WfEngine.stats`
- c_wavefront_base.h, used by intern object encode pp lex lower unit preamble b1 codegen opt cxx_text cxx_tape cxx_index entry in cc opt cxx wf
  b1-test: `WfEngine.failed`
- c_wavefront_base.h, used by intern pp lex lower unit capture b1 cxx_tape in cc opt cxx wf b1-test: `WfTile.count`
- c_wavefront_base.h, used by intern pp lex lower unit preamble trace capture b1 codegen opt cxx_tape in cc opt cxx wf b1-test: `WfEngine.tile`
- c_wavefront_base.h, used by intern pp lex unit preamble cxx_text in cc opt cxx wf b1-test: `WfEngine.cur_src_start`
- c_wavefront_base.h, used by intern pp lower unit preamble b1 cli in cc opt cxx wf b1-test: `WfEngine.pp_strict_ansi`
- c_wavefront_base.h, used by intern pp lower unit preamble capture in cc opt cxx wf b1-test: `WfEngine.src_len`
- c_wavefront_base.h, used by intern pp unit in cc opt cxx wf b1-test: `WfTile.saw_float`
- c_wavefront_base.h, used by intern pp unit preamble in cc opt cxx wf b1-test: `WfEngine.batch_ident_persist`
- c_wavefront_base.h, used by intern pp unit preamble b1 in cc opt cxx wf b1-test: `WfEngine.src_arena_used`
- c_wavefront_base.h, used by intern pp unit preamble capture in cc opt cxx wf b1-test: `WfTile.dyn_line_count`
- c_wavefront_base.h, used by intern pp unit preamble cli entry in cc opt cxx wf b1-test: `WfEngine.batch_mode`
- c_wavefront_base.h, used by intern pp unit preamble cxx_text cli in cc opt cxx wf b1-test: `WfEngine.src_arena`
- c_wavefront_base.h, used by lex unit cxx_text in cc opt cxx wf b1-test: `WfEngine.src_mapped_len`
- c_wavefront_base.h, used by lower b1 in opt b1-test: `WfEngine.b1_refused`
- c_wavefront_base.h, used by lower b1 codegen in opt b1-test: `WfEngine.b1_error`
- c_wavefront_base.h, used by lower trace in cc opt cxx wf b1-test: `WfEngine.cur_fn_body_start`
- c_wavefront_base.h, used by lower unit in wf: `WfEngine.trace_on`
- c_wavefront_base.h, used by lower unit capture in cc opt cxx wf b1-test: `WfTile.rbrace_b0_mask`
- c_wavefront_base.h, used by lower unit capture b1 opt in cc opt cxx wf b1-test: `WfEngine.lazy_static_fns`
- c_wavefront_base.h, used by lower unit trace in wf: `WfEngine.rec`
- c_wavefront_base.h, used by numeral lex lower unit codegen in cc opt cxx wf b1-test: `WfEngine.fail_text`
- c_wavefront_base.h, used by object in cc opt cxx wf b1-test: `WfTimings.total_text_bytes`
- c_wavefront_base.h, used by object encode pp lex lower unit trace in wf: `WfEngine.census`
- c_wavefront_base.h, used by object encode pp lower unit preamble codegen cli entry in cc opt cxx wf b1-test: `WfEngine.fail_reason`
- c_wavefront_base.h, used by object lower in wf: `WfCensus.data_reloc_seen`
- c_wavefront_base.h, used by object lower unit preamble b1 in cc opt cxx wf b1-test: `WfEngine.outside_fns`
- c_wavefront_base.h, used by pp lex in cc opt cxx wf b1-test: `WfTimings.total_tokens`
- c_wavefront_base.h, used by pp lex preamble cli entry in cc opt cxx wf b1-test: `WfEngine.dep_track`
- c_wavefront_base.h, used by pp lex unit preamble in cc opt cxx wf b1-test: `WfEngine.pp_baked_lazy`
- c_wavefront_base.h, used by pp lower unit preamble capture b1 codegen opt opt_cli entry in opt b1-test: `WfEngine.opt`
- c_wavefront_base.h, used by pp preamble cli in cc opt cxx wf b1-test: `WfEngine.pp_nostdinc`
- c_wavefront_base.h, used by preamble cli entry in cc opt cxx wf b1-test: `WfEngine.batch_rem_plus1`
- c_wavefront_base.h, used by scan intern in cc opt cxx wf b1-test: `WfTile.exp_hole`
- c_wavefront_base.h, used by scan intern pp lex lower unit preamble capture b1 cxx_text cxx_tape cxx_index cxx_print in cc opt cxx wf b1-test:
  `WfEngine.src`
- c_wavefront_base.h, used by scan intern pp lex unit cxx_text cxx_names cxx_tape cxx_index cxx_print cli entry in cxx: `WfEngine.cxx`
- c_wavefront_base.h, used by scan intern pp lex unit preamble in cc opt cxx wf b1-test: `WfTile.tok_len`
- c_wavefront_base.h, used by scan intern pp lower unit preamble capture b1 cxx_text cxx_index cxx_print in cc opt cxx wf b1-test:
  `WfEngine.src_arena_cap`
- c_wavefront_base.h, used by scan intern pp unit preamble in cc opt cxx wf b1-test: `WfEngine.warm_reset_count`
- c_wavefront_base.h, used by type in cc opt cxx wf b1-test: `WfPreUndoFnSig.pad`
- c_wavefront_base.h, used by type intern pp lower unit preamble in cc opt cxx wf b1-test: `WfEngine.last_pre_ent`
- c_wavefront_base.h, used by type pp lower unit preamble in cc opt cxx wf b1-test: `WfEngine.pre_mut_mask`
- c_wavefront_base.h, used by unit capture in cc opt cxx wf b1-test: `WfEngine.use_dense_huge`
- c_wavefront_base.h, used by unit entry in cc opt cxx wf b1-test: `WfEngine.tile_target`
- c_wavefront_base.h, used by unit preamble cli in cc opt cxx wf b1-test: `WfEngine.cli_include_count`
- c_wavefront_base.h, used by unit preamble cli entry in cc opt cxx wf b1-test: `WfEngine.deferred_warm_reset`
- c_wavefront_pp.c, used by pp in cc opt cxx wf b1-test: `WfPpExpFrame.arg_count`, `WfPpExpFrame.arg_flags`, `WfPpExpFrame.arg_len`,
  `WfPpExpFrame.arg_start`, `WfPpExpFrame.arg_tok_base`, `WfPpExpFrame.cur_body_i`, `WfPpExpFrame.hs_len`, `WfPpExpFrame.hs_off`,
  `WfPpExpFrame.in_base`, `WfPpExpFrame.in_sp`, `WfPpExpFrame.inv_flags`, `WfPpExpFrame.inv_src_off`, `WfPpExpFrame.is_prescan`,
  `WfPpExpFrame.is_va_pred`, `WfPpExpFrame.macro_id`, `WfPpExpFrame.out_base`, `WfPpExpFrame.out_cnt`, `WfPpExpFrame.pending_space`,
  `WfPpExpFrame.pre_done`, `WfPpExpFrame.pre_len`, `WfPpExpFrame.pre_param`, `WfPpExpFrame.pre_start`, `WfPpExpFrame.subst_base`,
  `WfPpExpFrame.va_gap_len`, `WfPpExpFrame.va_gap_off`, `WfPpExpFrame.va_pred_bi`

### engine: enumerators

- c_wavefront_base.h, used by trace in wf: `WF_CFORM_FRAME`, `WF_CFORM_GLOBAL`, `WF_CFORM_HOME`, `WF_CFORM_IMM`, `WF_CFORM_MEM`, `WF_CFORM_NONE`,
  `WF_CFORM_TEMP`, `WF_CSTMT_ASM`, `WF_CSTMT_BLOCK`, `WF_CSTMT_BREAK`, `WF_CSTMT_CASE`, `WF_CSTMT_CONTINUE`, `WF_CSTMT_DECL`, `WF_CSTMT_DO`,
  `WF_CSTMT_ELSE`, `WF_CSTMT_EMPTY`, `WF_CSTMT_EXPR`, `WF_CSTMT_FOR`, `WF_CSTMT_GOTO`, `WF_CSTMT_IF`, `WF_CSTMT_LABEL`, `WF_CSTMT_RETURN`,
  `WF_CSTMT_SWITCH`, `WF_CSTMT_WHILE`, `WF_CTY_F32`, `WF_CTY_F64`, `WF_CTY_I128`, `WF_CTY_LDOUBLE`, `WF_CTY_PTR`, `WF_CTY_STRUCT`, `WF_CTY_VEC`,
  `WF_CTY_VOID_OTHER`, `WF_REV_COUNT`, `WF_REV_MEMBER`, `WF_STG_COUNT`
- c_wavefront_base.h, used by lower in wf: `WF_CSKIP_ASM_TOK`, `WF_CSKIP_ATTR_TOK`, `WF_CSKIP_CALL_ARG_STALL`, `WF_CSKIP_ENUM_STALL`,
  `WF_CSKIP_EXTENSION_TOK`, `WF_CSKIP_FILE_BAD_TYPE`, `WF_CSKIP_FILE_DECL_TAIL`, `WF_CSKIP_FILE_EXTENSION`, `WF_CSKIP_FILE_PRAGMA_PACK`,
  `WF_CSKIP_FILE_SEMI`, `WF_CSKIP_FILE_STATIC_ASSERT`, `WF_CSKIP_FILE_TYPEDEF_STALL`, `WF_CSKIP_FILE_UNPARSED_DECL`, `WF_CSKIP_INIT_EXCESS_ARRAY`,
  `WF_CSKIP_INIT_EXCESS_SCALAR`, `WF_CSKIP_INIT_EXCESS_STRUCT`, `WF_CSKIP_INIT_GLOBAL_STALL`, `WF_CSKIP_INIT_LOCAL_STALL`, `WF_CSKIP_KR_PARAM_STALL`,
  `WF_CSKIP_LOCAL_BAD_TYPE`, `WF_CSKIP_LOCAL_DECL_STALL`, `WF_CSKIP_LOCAL_TYPEDEF_STALL`, `WF_CSKIP_STMT_ASSERT_VOID0`, `WF_CSKIP_STMT_EXPR_STALL`,
  `WF_CSKIP_STMT_EXTENSION`, `WF_CSKIP_STMT_PRAGMA_PACK`, `WF_CSKIP_STMT_SEMI`, `WF_CSKIP_STMT_STATIC_ASSERT`, `WF_CSKIP_STRUCT_BAD_TYPE`,
  `WF_CSKIP_STRUCT_MEMBER_STALL`, `WF_CSKIP_STRUCT_NESTED_STALL`, `WF_CSKIP_STRUCT_SEMI`, `WF_REV_ASSIGN`, `WF_REV_BINOP`
- c_wavefront_base.h, used by intern lower b1 in cc opt cxx wf b1-test: `WF_TOK_KW_ALIGNOF`, `WF_TOK_KW_ATOMIC_ADD_FETCH`,
  `WF_TOK_KW_ATOMIC_CMPXCHG_N`, `WF_TOK_KW_ATOMIC_EXCHANGE_N`, `WF_TOK_KW_ATOMIC_FETCH_ADD`, `WF_TOK_KW_ATOMIC_FETCH_AND`,
  `WF_TOK_KW_ATOMIC_FETCH_OR`, `WF_TOK_KW_ATOMIC_FETCH_SUB`, `WF_TOK_KW_ATOMIC_STORE_N`, `WF_TOK_KW_ATOMIC_SUB_FETCH`, `WF_TOK_KW_BUILTIN_BSWAP16`,
  `WF_TOK_KW_BUILTIN_BSWAP32`, `WF_TOK_KW_BUILTIN_BSWAP64`, `WF_TOK_KW_BUILTIN_CEIL`, `WF_TOK_KW_BUILTIN_CLZ`, `WF_TOK_KW_BUILTIN_CLZLL`,
  `WF_TOK_KW_BUILTIN_CTZ`, `WF_TOK_KW_BUILTIN_CTZLL`, `WF_TOK_KW_BUILTIN_EXPECT`, `WF_TOK_KW_BUILTIN_FLOOR`, `WF_TOK_KW_BUILTIN_INF`,
  `WF_TOK_KW_BUILTIN_INFF`, `WF_TOK_KW_BUILTIN_NANF`, `WF_TOK_KW_BUILTIN_OFFSETOF`, `WF_TOK_KW_BUILTIN_VA_COPY`, `WF_TOK_KW_BUILTIN_VA_END`,
  `WF_TOK_KW_BUILTIN_VA_START`, `WF_TOK_KW_GENERIC`, `WF_TOK_KW_SYNC_SYNCHRONIZE`
- c_wavefront_base.h, used by pp in cc opt cxx wf b1-test: `WF_CMAC_DYNAMIC`, `WF_CMAC_EMPTY`, `WF_CMAC_FUNC_D1B`, `WF_CMAC_FUNC_D2_FLAT8`,
  `WF_CMAC_FUNC_D2_PASTE9`, `WF_CMAC_FUNC_D2_PLAIN`, `WF_CMAC_FUNC_EMPTY`, `WF_CMAC_FUNC_WRAP_EMPTY`, `WF_CMAC_OBJ_FLAT`, `WF_CMAC_OBJ_PLAIN`,
  `WF_CMAC_SINGLE`, `WF_CMAC_SLOW_PROSSER`, `WF_MAC_DYNAMIC`, `WF_MAC_EMPTY`, `WF_MAC_FUNC`, `WF_MAC_OBJECT`, `WF_MAC_SINGLE`, `WF_TOK_KW_FIRST`,
  `WF_TOK_PP_EMPTY`, `WF_TOK_PP_PARAM`, `WF_TOK_PP_PLACEMARKER`, `WF_TOK_PP_VA_OPT_OPEN`, `WF_TOK_PRAGMA_OP`
- c_wavefront_base.h, used by intern lower capture b1 in cc opt cxx wf b1-test: `WF_TOK_KW_ALIGNAS`, `WF_TOK_KW_ATTRIBUTE`, `WF_TOK_KW_CHAR`,
  `WF_TOK_KW_COMPLEX`, `WF_TOK_KW_CONST`, `WF_TOK_KW_EXTENSION`, `WF_TOK_KW_EXTERN`, `WF_TOK_KW_INLINE`, `WF_TOK_KW_INT`, `WF_TOK_KW_LONG`,
  `WF_TOK_KW_NORETURN`, `WF_TOK_KW_SHORT`, `WF_TOK_KW_SIGNED`, `WF_TOK_KW_SIZEOF`, `WF_TOK_KW_STATIC_ASSERT`, `WF_TOK_KW_TYPEOF`,
  `WF_TOK_KW_UNSIGNED`, `WF_TOK_KW_VOLATILE`
- c_wavefront_base.h, used by intern lower trace capture b1 in cc opt cxx wf b1-test: `WF_TOK_KW_ASM`, `WF_TOK_KW_AUTO`, `WF_TOK_KW_BOOL`,
  `WF_TOK_KW_DOUBLE`, `WF_TOK_KW_ENUM`, `WF_TOK_KW_FLOAT`, `WF_TOK_KW_FLOAT128`, `WF_TOK_KW_INT128`, `WF_TOK_KW_REGISTER`, `WF_TOK_KW_RESTRICT`,
  `WF_TOK_KW_STATIC`, `WF_TOK_KW_STRUCT`, `WF_TOK_KW_THREAD_LOCAL`, `WF_TOK_KW_TYPEDEF`, `WF_TOK_KW_UNION`, `WF_TOK_KW_VOID`
- c_wavefront_base.h, used by lower in cc opt cxx wf b1-test: `WF_CTRL_DO`, `WF_CTRL_ELSE`, `WF_CTRL_ENDLESS`, `WF_CTRL_FOR`, `WF_CTRL_IF`,
  `WF_CTRL_KNOWN_IF`, `WF_CTRL_LAST_ELSE`, `WF_CTRL_SWITCH`, `WF_CTRL_WHILE`, `WF_PHRASE_FUNCTION`, `WF_PHRASE_OBJECT`, `WF_PHRASE_TYPEDEF`,
  `WF_REV_UNARY`, `WF_STG_FILE_SCOPE`, `WF_STG_FUNC_BODY`, `WF_TOK_KW_BASE`
- c_wavefront_base.h, used by intern lower trace b1 in cc opt cxx wf b1-test: `WF_TOK_KW_ATOMIC_FETCH_XOR`, `WF_TOK_KW_ATOMIC_LOAD_N`,
  `WF_TOK_KW_BREAK`, `WF_TOK_KW_BUILTIN_VA_ARG`, `WF_TOK_KW_CASE`, `WF_TOK_KW_CONTINUE`, `WF_TOK_KW_DEFAULT`, `WF_TOK_KW_DO`, `WF_TOK_KW_ELSE`,
  `WF_TOK_KW_FOR`, `WF_TOK_KW_GOTO`, `WF_TOK_KW_IF`, `WF_TOK_KW_SWITCH`, `WF_TOK_KW_WHILE`
- c_wavefront_base.h, used by lex in wf: `WF_CDIR_DEFINE`, `WF_CDIR_ENDIF`, `WF_CDIR_IF`, `WF_CDIR_IFDEF`, `WF_CDIR_IFNDEF`, `WF_CDIR_INCLUDE`,
  `WF_CDIR_INCLUDE_NEXT`, `WF_CDIR_OTHER`, `WF_CDIR_PRAGMA`, `WF_CDIR_UNDEF`
- c_wavefront_base.h, used by scan pp lex lower b1 in cc opt cxx wf b1-test: `WF_TOK_AND_ASSIGN`, `WF_TOK_DIV_ASSIGN`, `WF_TOK_MOD_ASSIGN`,
  `WF_TOK_MUL_ASSIGN`, `WF_TOK_OR_ASSIGN`, `WF_TOK_SHL_ASSIGN`, `WF_TOK_XOR_ASSIGN`
- c_wavefront_base.h, used by unit in cc opt cxx wf b1-test: `WF_CMAC_HDR_REPLAY`, `WF_STG_INTERN`, `WF_STG_LEX`, `WF_STG_PP`, `WF_STG_STRUCT`
- c_wavefront_base.h, used by integer scan pp lex lower b1 in cc opt cxx wf b1-test: `WF_TOK_AMP`, `WF_TOK_BITOR`, `WF_TOK_BITXOR`, `WF_TOK_PERCENT`
- c_wavefront_base.h, used by scan pp lex constant lower b1 in cc opt cxx wf b1-test: `WF_TOK_BITNOT`, `WF_TOK_LAND`, `WF_TOK_LNOT`, `WF_TOK_LOR`
- c_wavefront_base.h, used by integer scan pp lex constant lower b1 in cc opt cxx wf b1-test: `WF_TOK_EQ`, `WF_TOK_LT`, `WF_TOK_NE`
- c_wavefront_base.h, used by intern lower in cc opt cxx wf b1-test: `WF_TOK_KW_BUILTIN_SIGNBIT`, `WF_TOK_KW_BUILTIN_SIGNBITF`,
  `WF_TOK_KW_BUILTIN_SIGNBITL`
- c_wavefront_base.h, used by scan intern pp lex lower b1 in cc opt cxx wf b1-test: `WF_TOK_ADD_ASSIGN`, `WF_TOK_DEC`, `WF_TOK_SUB_ASSIGN`
- c_wavefront_base.h, used by integer scan intern pp lex constant lower capture b1 in cc opt cxx wf b1-test: `WF_TOK_MINUS`, `WF_TOK_PLUS`
- c_wavefront_base.h, used by integer scan pp lex constant lower b1 cxx_tape in cc opt cxx wf b1-test: `WF_TOK_GE`, `WF_TOK_LE`
- c_wavefront_base.h, used by integer scan pp lex constant lower capture b1 in cc opt cxx wf b1-test: `WF_TOK_SHL`, `WF_TOK_SLASH`
- c_wavefront_base.h, used by intern constant lower in cc opt cxx wf b1-test: `WF_TOK_KW_IMAG`, `WF_TOK_KW_REAL`
- c_wavefront_base.h, used by lex in cc opt cxx wf b1-test: `WF_CDIR_ELIF`, `WF_CDIR_ELSE`
- c_wavefront_base.h, used by scan intern pp lex lower trace capture b1 in cc opt cxx wf b1-test: `WF_TOK_LBRACE`, `WF_TOK_RBRACE`
- c_wavefront_base.h, used by scan pp lex lower in cc opt cxx wf b1-test: `WF_TOK_QUESTION`, `WF_TOK_STRAY`
- c_wavefront_base.h, used by scan pp lex lower trace capture b1 in cc opt cxx wf b1-test: `WF_TOK_RPAREN`, `WF_TOK_SEMI`
- c_wavefront_base.h, used by scan pp lex lower trace capture b1 cxx_tape in cc opt cxx wf b1-test: `WF_TOK_COLON`, `WF_TOK_LPAREN`
- c_wavefront_base.h, used by scan pp lower in cc opt cxx wf b1-test: `WF_TOK_PP_PASTE`, `WF_TOK_PP_STR`
- c_wavefront_base.h, used by b1 in opt b1-test: `WF_B1_ERROR_HOLDS`
- c_wavefront_base.h, used by b1 codegen in opt b1-test: `WF_B1_ERROR_ASKS`
- c_wavefront_base.h, used by encode in cc opt cxx wf b1-test: `WF_STG_ENCODE`
- c_wavefront_base.h, used by integer scan intern pp lex constant lower b1 cxx_tape in cc opt cxx wf b1-test: `WF_TOK_GT`
- c_wavefront_base.h, used by integer scan pp lex constant lower capture b1 cxx_tape in cc opt cxx wf b1-test: `WF_TOK_SHR`
- c_wavefront_base.h, used by integer scan pp lex constant lower trace capture b1 cxx_tape in cc opt cxx wf b1-test: `WF_TOK_STAR`
- c_wavefront_base.h, used by intern lower trace in cc opt cxx wf b1-test: `WF_TOK_KW_RETURN`
- c_wavefront_base.h, used by intern pp in cc opt cxx wf b1-test: `WF_TOK_OTHER`
- c_wavefront_base.h, used by intern pp lex lower trace capture b1 cxx_text in cc opt cxx wf b1-test: `WF_TOK_INT`
- c_wavefront_base.h, used by intern pp lex lower unit preamble trace capture b1 cxx_text cxx_tape in cc opt cxx wf b1-test: `WF_TOK_IDENT`
- c_wavefront_base.h, used by intern pp lower b1 cxx_text cxx_tape in cc opt cxx wf b1-test: `WF_TOK_PP_NUMBER`
- c_wavefront_base.h, used by intern pp lower unit trace b1 in cc opt cxx wf b1-test: `WF_TOK_FLOAT`
- c_wavefront_base.h, used by intern pp unit preamble cxx_text cxx_tape in cc opt cxx wf b1-test: `WF_TOK_MACRO_IDENT`
- c_wavefront_base.h, used by lex lower in cc opt cxx wf b1-test: `WF_TOK_RAW_BYTES`
- c_wavefront_base.h, used by lower codegen in opt b1-test: `WF_B1_ERROR_STANDS`
- c_wavefront_base.h, used by lower trace in wf: `WF_REV_CALL`
- c_wavefront_base.h, used by object unit in cc opt cxx wf b1-test: `WF_STG_ELF_WRITE`
- c_wavefront_base.h, used by pp in wf: `WF_CMAC_FUNC_1P_BURST`
- c_wavefront_base.h, used by pp cxx_tape in cc opt cxx wf b1-test: `WF_TOK_PP_VA_OPT_CLOSE`
- c_wavefront_base.h, used by pp lex lower trace capture b1 cxx_text cxx_tape in cc opt cxx wf b1-test: `WF_TOK_STR`
- c_wavefront_base.h, used by pp lower in cc opt cxx wf b1-test: `WF_TOK_KW_LAST`
- c_wavefront_base.h, used by pp lower b1 in cc opt cxx wf b1-test: `WF_TOK_EOF`
- c_wavefront_base.h, used by pp lower capture b1 cxx_tape in cc opt cxx wf b1-test: `WF_TOK_PRAGMA_PACK`
- c_wavefront_base.h, used by pp unit in cc opt cxx wf b1-test: `WF_MAC_LAZY`
- c_wavefront_base.h, used by scan intern in cc opt cxx wf b1-test: `WF_TOK_NUMBER_HEAD`
- c_wavefront_base.h, used by scan intern lex lower trace capture b1 in cc opt cxx wf b1-test: `WF_TOK_CHAR`
- c_wavefront_base.h, used by scan intern pp lex constant lower capture b1 in cc opt cxx wf b1-test: `WF_TOK_COMMA`
- c_wavefront_base.h, used by scan intern pp lex lower b1 cxx_tape in cc opt cxx wf b1-test: `WF_TOK_INC`
- c_wavefront_base.h, used by scan intern pp lex lower capture b1 cxx_tape in cc opt cxx wf b1-test: `WF_TOK_ASSIGN`
- c_wavefront_base.h, used by scan intern pp lex lower cxx_text cxx_tape in cc opt cxx wf b1-test: `WF_TOK_SPELL`
- c_wavefront_base.h, used by scan intern pp lex lower trace b1 cxx_tape in cc opt cxx wf b1-test: `WF_TOK_ARROW`
- c_wavefront_base.h, used by scan intern pp lex lower trace capture b1 cxx_tape in cc opt cxx wf b1-test: `WF_TOK_DOT`
- c_wavefront_base.h, used by scan intern pp lower trace capture b1 in cc opt cxx wf b1-test: `WF_TOK_INT64`
- c_wavefront_base.h, used by scan pp lex lower b1 cxx_tape in cc opt cxx wf b1-test: `WF_TOK_SHR_ASSIGN`
- c_wavefront_base.h, used by scan pp lex lower capture b1 in cc opt cxx wf b1-test: `WF_TOK_LBRACKET`
- c_wavefront_base.h, used by scan pp lex lower capture b1 cxx_tape in cc opt cxx wf b1-test: `WF_TOK_RBRACKET`
- c_wavefront_base.h, used by unit preamble in cc opt cxx wf b1-test: `WF_STG_READ`

### engine: macros

- c_wavefront_always_inline.c, used by lower in cc opt cxx wf b1-test: `BUSTER_WF_AI_MAX_CALL_TOKENS`, `BUSTER_WF_AI_MAX_DEFS`,
  `BUSTER_WF_AI_MAX_DEPTH`, `BUSTER_WF_AI_MAX_FNS`, `BUSTER_WF_AI_MAX_FN_TOKENS`, `BUSTER_WF_AI_MAX_NEEDED_TOKENS`, `BUSTER_WF_AI_MAX_PARAMS`,
  `BUSTER_WF_AI_MAX_TAG_EXPANSIONS`, `BUSTER_WF_AI_MAX_TOKENS`
- c_wavefront_base.h, used by lower in cc opt cxx wf b1-test: `BUSTER_WF_ATTR_MEMOS`, `BUSTER_WF_CAST_STACK_CAP`, `BUSTER_WF_CENSUS_NOTE_CALL`,
  `BUSTER_WF_CENSUS_NOTE_IND_JMP`, `BUSTER_WF_CENSUS_NOTE_SWITCH_TABLE`, `BUSTER_WF_COND_HOLDS`, `BUSTER_WF_COND_KNOWN`, `BUSTER_WF_COND_OUTERMOST`,
  `BUSTER_WF_CONST_POOL`, `BUSTER_WF_CTRL_STEP_BITS`, `BUSTER_WF_DEAD_NAMES_FIRST`, `BUSTER_WF_HOT_BE`, `BUSTER_WF_HOT_BE_HEAD`,
  `BUSTER_WF_HOT_BE_PM`, `BUSTER_WF_HOT_BE_PM_CC`, `BUSTER_WF_INIT_NOTES`, `BUSTER_WF_INIT_NOTE_HEADS`, `BUSTER_WF_INIT_RANGES`,
  `BUSTER_WF_INIT_REPS`, `BUSTER_WF_LEAVES_END`, `BUSTER_WF_LEAVES_ROUND`, `BUSTER_WF_MAX_CLEANUPS`, `BUSTER_WF_MAX_FN_FIXUPS`,
  `BUSTER_WF_MAX_GOTO_LABELS`, `BUSTER_WF_MAX_INIT_FNS`, `BUSTER_WF_MAX_LATE_OBJECTS`, `BUSTER_WF_MAX_PRAGMA_WEAK`, `BUSTER_WF_MAX_SYM_ALIASES`,
  `BUSTER_WF_MOP_NO_RETURN`, `BUSTER_WF_PHRASE_MEMOS`, `BUSTER_WF_PRESERVE_UNLIKELY`, `BUSTER_WF_PRESERVE_WARM_PM`, `BUSTER_WF_SC_BRANCHES`,
  `BUSTER_WF_SC_DECIDED`, `BUSTER_WF_SC_LABEL_MASK`, `BUSTER_WF_SC_OUTERMOST`, `BUSTER_WF_SIG_PLAN_MAX_PARAMS`, `BUSTER_WF_TAIL_MEMOS`,
  `BUSTER_WF_UNLIKELY_OZ`, `BUSTER_WF_WARM`
- c_wavefront_base.h, used by pp in cc opt cxx wf b1-test: `BUSTER_WF_CH_COND`, `BUSTER_WF_CH_CONDS_MAX`, `BUSTER_WF_CH_DU_MAX`,
  `BUSTER_WF_CH_ITEMS_MAX`, `BUSTER_WF_CH_MAX`, `BUSTER_WF_CH_SPAN`, `BUSTER_WF_DEP_SEEN_SLOTS`, `BUSTER_WF_FLAT_MAX`, `BUSTER_WF_MAC_ALWAYS_PLAIN`,
  `BUSTER_WF_MAC_GNU_VA`, `BUSTER_WF_MAC_HAS_INT`, `BUSTER_WF_MAC_HAS_PASTE`, `BUSTER_WF_MAC_USES_PARAMS`, `BUSTER_WF_MAC_VARIADIC`,
  `BUSTER_WF_MAC_VA_OPT`, `BUSTER_WF_MAX_INC_DEPTH`, `BUSTER_WF_MAX_PUSH_MACROS`, `BUSTER_WF_PP_APART`, `BUSTER_WF_PP_ARITY_LEAST`,
  `BUSTER_WF_PP_ARITY_NONE`, `BUSTER_WF_PP_EXP_FRAMES_LOCAL`, `BUSTER_WF_PP_FAST_ARITY_SHIFT`, `BUSTER_WF_PP_FAST_PLACE_MASK`,
  `BUSTER_WF_PP_MAX_PARAMS`, `BUSTER_WF_PP_NO_EXPAND`, `BUSTER_WF_PP_PARAM_RAW`, `BUSTER_WF_PP_PARAM_STR`, `BUSTER_WF_PP_PARAM_STR_EXP`,
  `BUSTER_WF_PP_SPACE`, `BUSTER_WF_PRAGMA_VIS_POP`, `BUSTER_WF_PRESERVE_END`, `BUSTER_WF_PRE_UNDO_UNDEFS`
- c_wavefront_base.h, used by unit in cc opt cxx wf b1-test: `BUSTER_WF_MAX_ARRAYS`, `BUSTER_WF_PP_HS_CAP`, `BUSTER_WF_PP_WORK_CAP`,
  `BUSTER_WF_PSNAP_MAX_IDENTS`, `BUSTER_WF_PSNAP_MAX_LITS`, `BUSTER_WF_PSNAP_MAX_MACROS`, `BUSTER_WF_PSNAP_MAX_PARAMS`, `BUSTER_WF_PSNAP_MAX_STR`,
  `BUSTER_WF_PSNAP_MAX_TOKS`, `BUSTER_WF_SRC_ARENA_BYTES`
- c_wavefront_base.h, used by intern in cc opt cxx wf b1-test: `BUSTER_WF_INTERN_BLK`, `BUSTER_WF_PRE_BLOOM_WORDS`, `BUSTER_WF_PRE_UNDO_ASMS`,
  `BUSTER_WF_PRE_UNDO_BINDS`, `BUSTER_WF_PRE_UNDO_PROTOS`, `BUSTER_WF_PRE_UNDO_SYMS`, `BUSTER_WF_PRE_UNDO_TAGS`, `BUSTER_WF_PRE_UNDO_TY_EXTRA`
- c_wavefront_base.h, used by pp unit in cc opt cxx wf b1-test: `BUSTER_WF_HDR_HT_SIZE`, `BUSTER_WF_MAC_HAS_LINE`, `BUSTER_WF_MAX_MACROS`,
  `BUSTER_WF_MAX_VFS_HDRS`, `BUSTER_WF_PP_EXP_FRAMES_CAP`
- c_wavefront_base.h, used by type in cc opt cxx wf b1-test: `BUSTER_WF_PRE_POST_MEMB_SLOTS`, `BUSTER_WF_PRE_UNDO_FN_SIGS`,
  `BUSTER_WF_PRE_UNDO_STRUCTS`, `BUSTER_WF_TYEX_DEEP_CAP`, `BUSTER_WF_TYEX_FAR_CAP`
- c_wavefront_base.h, used by preamble in cc opt cxx wf b1-test: `BUSTER_WF_PMUT_INL_DEFS`, `BUSTER_WF_PRE_MAX_ENTRIES`, `BUSTER_WF_PRE_MAX_REASONS`,
  `BUSTER_WF_PRE_SAVED_SYMS`
- c_wavefront_base.h, used by lower b1 in cc opt cxx wf b1-test: `BUSTER_WF_EXPR_STACK_CAP`, `BUSTER_WF_MAX_CONTROL`, `BUSTER_WF_MEMB_L1_SHIFT`
- c_wavefront_base.h, used by type lower in cc opt cxx wf b1-test: `BUSTER_WF_COLD_OZ`, `BUSTER_WF_SIG_INLINE_PARAMS`, `BUSTER_WF_WARM_OZ`
- c_wavefront_base.h, used by encode in cc opt cxx wf b1-test: `BUSTER_WF_HOT_ENC`, `BUSTER_WF_MAX_RAW_RELOCS`
- c_wavefront_base.h, used by encode in wf: `BUSTER_WF_MOP_SINK_BATCH`, `BUSTER_WF_MOP_SINK_TILE`
- c_wavefront_base.h, used by lower preamble in cc opt cxx wf b1-test: `BUSTER_WF_PMUT_LAZY_STRUCTS`, `BUSTER_WF_PMUT_STRUCT_FIELDS`
- c_wavefront_base.h, used by object lower in cc opt cxx wf b1-test: `BUSTER_WF_MAX_FN_ALIGNS`, `BUSTER_WF_MAX_SEC_OBJS`
- c_wavefront_base.h, used by pp cli in cc opt cxx wf b1-test: `BUSTER_WF_MAX_DEP_EXTRA`, `BUSTER_WF_MAX_INC_DIRS`
- c_wavefront_base.h, used by pp lex in cc opt cxx wf b1-test: `BUSTER_WF_END`, `BUSTER_WF_END_OZ`
- c_wavefront_base.h, used by pp lower in cc opt cxx wf b1-test: `BUSTER_WF_PRAGMA_VIS_PUSH`, `BUSTER_WF_PRESERVE_END_COLD_OZ`
- c_wavefront_base.h, used by pp lower capture in cc opt cxx wf b1-test: `BUSTER_WF_PRAGMA_VIS_BIT`, `BUSTER_WF_PRAGMA_WEAK_BIT`
- c_wavefront_base.h, used by pp preamble in cc opt cxx wf b1-test: `BUSTER_WF_PMUT_HDR_CACHE`, `BUSTER_WF_PRE_SRC_BASE`
- c_wavefront_base.h, used by b1 codegen in opt b1-test: `BUSTER_WF_B1_INVALID`
- c_wavefront_base.h, used by cli in cc opt cxx wf b1-test: `BUSTER_WF_MAX_CLI_DEFS`
- c_wavefront_base.h, used by constant in cc opt cxx wf b1-test: `BUSTER_WF_CONST_BYTES`
- c_wavefront_base.h, used by encode lower in cc opt cxx wf b1-test: `BUSTER_WF_MOP_RING_CAP`
- c_wavefront_base.h, used by intern capture in cc opt cxx wf b1-test: `BUSTER_WF_MAX_DYN_LINE`
- c_wavefront_base.h, used by intern pp lex lower cxx_tape in cc opt cxx wf b1-test: `BUSTER_WF_HOT_FE`
- c_wavefront_base.h, used by intern pp lex lower unit capture b1 in cc opt cxx wf b1-test: `BUSTER_WF_TILE_PAD`
- c_wavefront_base.h, used by intern pp lower unit preamble capture in cc opt cxx wf b1-test: `BUSTER_WF_MAX_IDENTS`
- c_wavefront_base.h, used by intern pp lower unit preamble cxx_tape entry in cc opt cxx wf b1-test: `BUSTER_WF_HUGE_PAGE`
- c_wavefront_base.h, used by lower in wf: `BUSTER_WF_MOP_SINK_FRAME`
- c_wavefront_base.h, used by lower unit in cc opt cxx wf b1-test: `BUSTER_WF_MAX_TAG_UNDO`
- c_wavefront_base.h, used by lower unit b1 in cc opt cxx wf b1-test: `BUSTER_WF_MAX_UNDO`
- c_wavefront_base.h, used by numeral intern pp lex in cc opt cxx wf b1-test: `BUSTER_WF_PRESERVE_WARM_FE`
- c_wavefront_base.h, used by numeral scan intern pp lex in cc opt cxx wf b1-test: `BUSTER_WF_PRESERVE_FE_COLD`
- c_wavefront_base.h, used by object in cc opt cxx wf b1-test: `BUSTER_WF_MAX_LABEL_DATA_FIXUPS`
- c_wavefront_base.h, used by object encode lower in cc opt cxx wf b1-test: `BUSTER_WF_PRESERVE_MOST`
- c_wavefront_base.h, used by object encode unit preamble in cc opt cxx wf b1-test: `BUSTER_WF_CHECK_LABELS`
- c_wavefront_base.h, used by object pp lower unit b1 entry in cc opt cxx wf b1-test: `BUSTER_WF_MADV_POPULATE_WRITE`
- c_wavefront_base.h, used by pp lex lower unit codegen opt in cc opt cxx wf b1-test: `BUSTER_WF_TILE_MAX`
- c_wavefront_base.h, used by pp unit cli in cc opt cxx wf b1-test: `BUSTER_WF_MAX_HDR_CACHE`
- c_wavefront_base.h, used by pp unit cxx_text entry in cc opt cxx wf b1-test: `BUSTER_WF_SRC_PAD`
- c_wavefront_base.h, used by scan intern lex lower in cc opt cxx wf b1-test: `BUSTER_WF_PRESERVE_END_COLD`
- c_wavefront_base.h, used by scan intern pp lex lower cxx_text cxx_names cxx_index in cc opt cxx wf b1-test: `BUSTER_WF_WARM_FE`
- c_wavefront_base.h, used by scan object pp lower unit preamble b1 entry in cc opt cxx wf b1-test: `BUSTER_WF_COLD_END`
- c_wavefront_base.h, used by trace in wf: `BUSTER_WF_PERF_MAX_EVENTS`
- c_wavefront_base.h, used by type intern encode pp lower in cc opt cxx wf b1-test: `BUSTER_WF_PRESERVE_COLD_OZ`
- c_wavefront_base.h, used by type lower trace capture b1 in cc opt cxx wf b1-test: `BUSTER_WF_MAX_PARAMS`
- c_wavefront_base.h, used by type lower unit in cc opt cxx wf b1-test: `BUSTER_WF_MAX_FN_SIGS`
- c_wavefront_base.h, used by type lower unit preamble in cc opt cxx wf b1-test: `BUSTER_WF_PMUT_STRUCTS`
- c_wavefront_base.h, used by type numeral scan intern object encode pp lex constant lower unit preamble trace ir capture b1 codegen opt cxx_text
  cxx_names cxx_tape cxx_index cli opt_cli entry in cc opt cxx wf b1-test: `BUSTER_WF_COLD`
- c_wavefront_base.h, used by type pp lex lower in cc opt cxx wf b1-test: `BUSTER_WF_PRESERVE_TAIL_COLD`
- c_wavefront_base.h, used by type scan intern object encode pp lex constant lower unit trace in cc opt cxx wf b1-test: `BUSTER_WF_PRESERVE_COLD`
- c_wavefront_base.h, used by type unit capture in cc opt cxx wf b1-test: `BUSTER_WF_MAX_STRUCTS`
- c_wavefront_base.h, used by type unit preamble in cc opt cxx wf b1-test: `BUSTER_WF_PMUT_FN_SIGS`
- c_wavefront_base.h, used by unit entry in cc opt cxx wf b1-test: `BUSTER_WF_SLAB_BYTES`
- c_wavefront_base.h, used by unit preamble in cc opt cxx wf b1-test: `BUSTER_WF_MEMB_L1_SIZE`

## integer

1 function, 1 inline function, 1 type, 3 enumerators.

### integer: functions

- c_wavefront_integer.c, used by pp constant in cc opt cxx wf b1-test: `wf_int_binary`

### integer: inline functions

- c_wavefront_integer.c, used by constant lower in cc opt cxx wf b1-test: `wf_int_wrap`

### integer: types

- c_wavefront_integer.c, used by pp constant in cc opt cxx wf b1-test: `WfIntOutcome`

### integer: enumerators

- c_wavefront_integer.c, used by constant in cc opt cxx wf b1-test: `WF_INT_FITS`, `WF_INT_OVERFLOWS`
- c_wavefront_integer.c, used by pp constant in cc opt cxx wf b1-test: `WF_INT_BY_ZERO`

## type

15 functions, 73 inline functions, 5 types, 66 fields, 1 enumerator, 55 macros.

### type: functions

- c_wavefront.c, used by lower unit in cc opt cxx wf b1-test: `wf_grow_fn_sigs_cold`, `wf_grow_struct_fields_cold`
- c_wavefront.c, used by unit in cc opt cxx wf b1-test: `wf_grow_structs_cold`
- c_wavefront_base.h, used by lower in cc opt cxx wf b1-test: `wf_fn_sig_ext_ensure_cold`, `wf_fn_sig_set_params_cold`, `wf_pre_undo_fn_sig_cold`,
  `wf_pre_undo_memb_cold`, `wf_pre_undo_struct_cold`
- c_wavefront_c17_cold.c, used by constant lower b1 in cc opt cxx wf b1-test: `wf_ty_deref_ext`
- c_wavefront_constant.c, used by constant lower in cc opt cxx wf b1-test: `wf_type_is_arithmetic`, `wf_type_real_format`, `wf_type_real_part`
- c_wavefront_type.c, used by constant lower in cc opt cxx wf b1-test: `wf_type_arithmetic`, `wf_type_promote`
- c_wavefront_type.c, used by lower in cc opt cxx wf b1-test: `wf_make_complex_type_cold`

### type: inline functions

- c_wavefront.c, used by lower in cc opt cxx wf b1-test: `wf_ensure_struct_cap`
- c_wavefront_base.h, used by lower in cc opt cxx wf b1-test: `wf_checked_size`, `wf_count_of_slot`, `wf_count_slot`, `wf_count_varies`,
  `wf_fn_sig_param_word`, `wf_param_pack`, `wf_param_word`, `wf_param_word_ex`, `wf_param_words`, `wf_ty_bf_size`, `wf_ty_deref`, `wf_ty_fnptr_word`,
  `wf_ty_is_narrow_int`, `wf_ty_is_narrow_reg_param`, `wf_ty_is_ptr_wide`, `wf_ty_is_void_pointer`, `wf_ty_ldouble_same`, `wf_ty_make_bitfield`,
  `wf_ty_make_narrow_bitfield`, `wf_ty_make_packed_bitfield`
- c_wavefront_base.h, used by lower b1 in cc opt cxx wf b1-test: `wf_array_dim`, `wf_fn_sig_param_type`, `wf_param_word_type`, `wf_ty_bf_bytes`,
  `wf_ty_bf_is_narrow`, `wf_ty_bf_off`, `wf_ty_bf_width`, `wf_ty_common`, `wf_ty_fn_type_of_fnptr`, `wf_ty_fnptr_desc_id`, `wf_ty_is_atomic`,
  `wf_ty_is_fn_type`, `wf_ty_is_fnptr`, `wf_ty_is_x87`, `wf_ty_promote_bitfield`, `wf_ty_size_log2`, `wf_tyex_deref`, `wf_tyex_of`, `wf_tyex_ptr`
- c_wavefront_base.h, used by constant lower capture b1 in cc opt cxx wf b1-test: `wf_ty_arr_id`, `wf_ty_is_bool`, `wf_ty_ptr`, `wf_ty_void`
- c_wavefront_base.h, used by lower capture b1 in cc opt cxx wf b1-test: `wf_fn_sig_is_variadic`, `wf_ty_bool`, `wf_ty_is_bitfield`,
  `wf_ty_is_float128`
- c_wavefront_base.h, used by lower trace capture b1 in cc opt cxx wf b1-test: `wf_ty_is_f64`, `wf_ty_is_float`, `wf_ty_is_ldouble`
- c_wavefront_base.h, used by numeral lower capture b1 in cc opt cxx wf b1-test: `wf_ty_float`, `wf_ty_float128`, `wf_ty_ldouble`
- c_wavefront_base.h, used by constant lower in cc opt cxx wf b1-test: `wf_type_int`, `wf_type_is_int`
- c_wavefront_base.h, used by capture in opt b1-test: `wf_ty_is_bool_pointee`
- c_wavefront_base.h, used by constant lower b1 in cc opt cxx wf b1-test: `wf_ty_strip_atomic`
- c_wavefront_base.h, used by constant lower trace b1 in cc opt cxx wf b1-test: `wf_ty_strip_bitfield`
- c_wavefront_base.h, used by constant lower trace capture b1 in cc opt cxx wf b1-test: `wf_ty_is_i128`
- c_wavefront_base.h, used by intern lower in cc opt cxx wf b1-test: `wf_tyex_code`
- c_wavefront_base.h, used by lower unit capture b1 in cc opt cxx wf b1-test: `wf_ty_i128`
- c_wavefront_base.h, used by scan intern pp lower capture b1 in cc opt cxx wf b1-test: `wf_ty_scalar`
- c_wavefront_c17_cold.c, used by lower b1 in cc opt cxx wf b1-test: `wf_ty_fnptr_desc_get`
- c_wavefront_constant.c, used by constant lower in cc opt cxx wf b1-test: `wf_type_int_bits`, `wf_type_int_unsigned`, `wf_type_is_pointer`,
  `wf_type_of_word`
- c_wavefront_constant.c, used by constant in cc opt cxx wf b1-test: `wf_type_is_real`
- c_wavefront_lower.c, used by constant lower b1 in cc opt cxx wf b1-test: `wf_type_pointee_size`
- c_wavefront_type.c, used by constant lower b1 in cc opt cxx wf b1-test: `wf_ty_is_complex`
- c_wavefront_type.c, used by lower in cc opt cxx wf b1-test: `wf_complex_elem_ty`
- c_wavefront_type.c, used by lower capture in cc opt cxx wf b1-test: `wf_si_is_complex`

### type: types

- c_wavefront_base.h, used by constant lower in cc opt cxx wf b1-test: `WfType`
- c_wavefront_base.h, used by lower unit preamble in cc opt cxx wf b1-test: `WfLazyStruct`
- c_wavefront_base.h, used by lower unit preamble capture b1 in cc opt cxx wf b1-test: `WfStructField`
- c_wavefront_base.h, used by unit b1 in cc opt cxx wf b1-test: `WfMemberCache`
- c_wavefront_base.h, used by unit preamble b1 in cc opt cxx wf b1-test: `WfMemberSet`

### type: fields

- c_wavefront_base.h, used by lower in cc opt cxx wf b1-test: `WfFnSig.abi_meta`, `WfFnSig.ext_off`, `WfFnSig.param_words`, `WfFnSig.plan_arg`,
  `WfFnSig.ret_plan`, `WfLazyStruct.attr_align`, `WfLazyStruct.is_packed`, `WfLazyStruct.is_union`, `WfLazyStruct.post_align`,
  `WfLazyStruct.pragma_pack`, `WfLazyStruct.tok_len`, `WfLazyStruct.tok_off`, `WfStructInfo.has_lazy`, `WfStructInfo.vec_elem_ty`
- c_wavefront_base.h, used by lower unit preamble in cc opt cxx wf b1-test: `WfEngine.arr_ht`, `WfEngine.arr_ht_slots`, `WfEngine.fn_sig_ext_used`,
  `WfEngine.lazy_structs`, `WfEngine.memb_dirty_count`, `WfEngine.memb_dirty_sets`, `WfEngine.member_l1_dirty`, `WfEngine.vec_type_count`
- c_wavefront_base.h, used by lower trace capture b1 in cc opt cxx wf b1-test: `WfStructField.byte_off`, `WfStructField.field_id`,
  `WfStructField.field_type`, `WfStructField.next_field`, `WfStructInfo.is_vector`
- c_wavefront_base.h, used by lower unit in cc opt cxx wf b1-test: `WfEngine.fn_sig_cap`, `WfEngine.struct_cap`, `WfEngine.struct_field_cap`,
  `WfStructInfo.complete`, `WfStructInfo.last_field`
- c_wavefront_base.h, used by lower preamble b1 in cc opt cxx wf b1-test: `WfMemberSet.byte_off`, `WfMemberSet.field_idx`, `WfMemberSet.field_type`,
  `WfMemberSet.full_key`
- c_wavefront_base.h, used by lower unit preamble b1 in cc opt cxx wf b1-test: `WfEngine.fn_sig_ext_words`, `WfEngine.member_l1`, `WfEngine.members`,
  `WfMemberCache.full_key`
- c_wavefront_base.h, used by lower b1 in cc opt cxx wf b1-test: `WfMemberCache.field_idx`, `WfMemberCache.packed_val`, `WfStructInfo.overlap_flags`
- c_wavefront_base.h, used by lower unit preamble trace capture b1 in cc opt cxx wf b1-test: `WfEngine.struct_count`, `WfEngine.struct_fields`,
  `WfEngine.structs`
- c_wavefront_base.h, used by constant lower unit preamble capture b1 in cc opt cxx wf b1-test: `WfEngine.arr_count`, `WfEngine.arr_info`
- c_wavefront_base.h, used by lower preamble in cc opt cxx wf b1-test: `WfEngine.last_ty_extra`, `WfEngine.vec_type_cache`
- c_wavefront_base.h, used by lower unit preamble capture b1 in cc opt cxx wf b1-test: `WfEngine.fn_sig_count`, `WfEngine.fn_sigs`
- c_wavefront_base.h, used by lower unit trace capture b1 in cc opt cxx wf b1-test: `WfStructInfo.first_field`, `WfStructInfo.size`
- c_wavefront_base.h, used by constant lower in cc opt cxx wf b1-test: `WfType.code`
- c_wavefront_base.h, used by constant lower unit capture in cc opt cxx wf b1-test: `WfArrayInfo.elem_count`
- c_wavefront_base.h, used by lower capture b1 in cc opt cxx wf b1-test: `WfFnSig.nparams`
- c_wavefront_base.h, used by lower trace in cc opt cxx wf b1-test: `WfStructField.bf_meta`
- c_wavefront_base.h, used by lower unit b1 in cc opt cxx wf b1-test: `WfArrayInfo.elem_stride`
- c_wavefront_base.h, used by lower unit capture in cc opt cxx wf b1-test: `WfArrayInfo.total_bytes`
- c_wavefront_base.h, used by lower unit capture b1 in cc opt cxx wf b1-test: `WfArrayInfo.elem_type`
- c_wavefront_base.h, used by lower unit preamble trace capture in cc opt cxx wf b1-test: `WfEngine.struct_field_count`
- c_wavefront_base.h, used by lower unit trace in cc opt cxx wf b1-test: `WfStructInfo.align`
- c_wavefront_base.h, used by pp constant lower in cc opt cxx wf b1-test: `WfType.word`
- c_wavefront_base.h, used by unit in cc opt cxx wf b1-test: `WfEngine.fn_sig_ext_cap`
- c_wavefront_base.h, used by unit preamble in cc opt cxx wf b1-test: `WfEngine.va_list_type`

### type: enumerators

- c_wavefront_base.h, used by constant lower in cc opt cxx wf b1-test: `WF_RANK_INT`

### type: macros

- c_wavefront_base.h, used by lower in cc opt cxx wf b1-test: `BUSTER_WF_FIELD_EX_SHIFT`, `BUSTER_WF_FN_TYPE_MARK`, `BUSTER_WF_MEMB_MASK`,
  `BUSTER_WF_OBJ_LIMIT`, `BUSTER_WF_SIG_META_NFP_SHIFT`, `BUSTER_WF_SIG_META_PLAN_BAD`, `BUSTER_WF_SIG_META_PLAN_MASK`, `BUSTER_WF_SIG_META_PLAN_OK`,
  `BUSTER_WF_SIG_META_VARIADIC`, `BUSTER_WF_STRUCT_HAS_ANON`, `BUSTER_WF_STRUCT_HAS_OVERLAP`, `BUSTER_WF_STRUCT_IS_UNION`,
  `BUSTER_WF_STRUCT_TRANSPARENT`, `BUSTER_WF_TYEX_CODE_DEEP`, `BUSTER_WF_TYEX_FUNC_DESIGNATOR`, `BUSTER_WF_TYEX_TOP`, `BUSTER_WF_TY_ID_MASK`,
  `BUSTER_WF_VLA_UNKNOWN`
- c_wavefront_base.h, used by lower b1 in cc opt cxx wf b1-test: `BUSTER_WF_FN_VM_LIST_SHIFT`, `BUSTER_WF_MEMB_SHIFT`, `BUSTER_WF_PARAM_EX_SHIFT`,
  `BUSTER_WF_STRUCT_HAS_UNION`, `BUSTER_WF_STRUCT_MEMBERS_INDEXED`, `BUSTER_WF_TYEX_BASE`, `BUSTER_WF_TYEX_DEEP_SHIFT`, `BUSTER_WF_TYEX_TOP_RESTRICT`,
  `BUSTER_WF_TYEX_TOP_VOLATILE`, `BUSTER_WF_TY_BITFIELD`, `BUSTER_WF_TY_COMPLEX_ARR`, `BUSTER_WF_TY_I128`
- c_wavefront_base.h, used by constant lower trace capture b1 in cc opt cxx wf b1-test: `BUSTER_WF_TY_PTR_MASK`, `BUSTER_WF_TY_VOID`
- c_wavefront_base.h, used by constant lower unit trace capture b1 in cc opt cxx wf b1-test: `BUSTER_WF_TY_ARRAY`, `BUSTER_WF_TY_STRUCT`
- c_wavefront_base.h, used by lower capture in cc opt cxx wf b1-test: `BUSTER_WF_TY_PELEM_SHIFT`, `BUSTER_WF_TY_PUNSIGNED`
- c_wavefront_base.h, used by lower capture b1 in cc opt cxx wf b1-test: `BUSTER_WF_TY_FLOAT`, `BUSTER_WF_TY_SID_MASK`
- c_wavefront_base.h, used by unit in cc opt cxx wf b1-test: `BUSTER_WF_FN_SIG_EXT_CAP`, `BUSTER_WF_MEMB_SETS`
- c_wavefront_base.h, used by constant lower in cc opt cxx wf b1-test: `BUSTER_WF_TY_ATOMIC`
- c_wavefront_base.h, used by constant lower unit capture b1 in cc opt cxx wf b1-test: `BUSTER_WF_TY_PTR_SHIFT`
- c_wavefront_base.h, used by intern constant lower capture in cc opt cxx wf b1-test: `BUSTER_WF_TY_MASK`
- c_wavefront_base.h, used by intern lower capture b1 in cc opt cxx wf b1-test: `BUSTER_WF_IDENT_TY_MASK`
- c_wavefront_base.h, used by lower trace b1 in cc opt cxx wf b1-test: `BUSTER_WF_PARAM_ID_MASK`
- c_wavefront_base.h, used by lower unit capture b1 in cc opt cxx wf b1-test: `BUSTER_WF_TY_ID_SHIFT`
- c_wavefront_base.h, used by object lower b1 in cc opt cxx wf b1-test: `BUSTER_WF_TYEX_TOP_CONST`
- c_wavefront_base.h, used by pp constant lower cxx_print in cc opt cxx wf b1-test: `BUSTER_WF_TY_SIZE_MASK`
- c_wavefront_base.h, used by pp lower in cc opt cxx wf b1-test: `BUSTER_WF_TY_AUTO_MARK`
- c_wavefront_base.h, used by pp lower unit trace capture b1 cxx_print in cc opt cxx wf b1-test: `BUSTER_WF_TY_UNSIGNED`
- c_wavefront_target.h, used by constant in cc opt cxx wf b1-test: `BUSTER_WF_TARGET_POINTER_BYTES`, `BUSTER_WF_TARGET_PTRDIFF_T`
- c_wavefront_target.h, used by lower in cc opt cxx wf b1-test: `BUSTER_WF_TARGET_LONG_DOUBLE`, `BUSTER_WF_TARGET_SIZE_T`
- c_wavefront_target.h, used by pp in cc opt cxx wf b1-test: `BUSTER_WF_TARGET_UINTMAX_T`

## predefs

24 macros, 25 tables.

### predefs: macros

- c_wavefront_predefs_baked.h, used by unit in cc opt wf b1-test: `BUSTER_WF_BAKED_BASE_FILE_ID`, `BUSTER_WF_BAKED_COUNTER_ID`,
  `BUSTER_WF_BAKED_DATE_ID`, `BUSTER_WF_BAKED_DEFINED_ID`, `BUSTER_WF_BAKED_FILE_ID`, `BUSTER_WF_BAKED_HAS_ATTRIBUTE_ID`,
  `BUSTER_WF_BAKED_HAS_BUILTIN_ID`, `BUSTER_WF_BAKED_HAS_EXTENSION_ID`, `BUSTER_WF_BAKED_HAS_FEATURE_ID`, `BUSTER_WF_BAKED_HAS_INCLUDE_ID`,
  `BUSTER_WF_BAKED_HAS_INCLUDE_NEXT_ID`, `BUSTER_WF_BAKED_LINE_ID`, `BUSTER_WF_BAKED_PP_MACRO_GEN`, `BUSTER_WF_BAKED_STR_USED`,
  `BUSTER_WF_BAKED_TIME_ID`, `BUSTER_WF_BAKED_VA_ARGS_ID`, `BUSTER_WF_BAKED_VA_LIST_TYPE`
- c_wavefront_predefs_baked.h, used by pp unit in cc opt wf b1-test: `BUSTER_WF_BAKED_F64_COUNT`, `BUSTER_WF_BAKED_I64_COUNT`,
  `BUSTER_WF_BAKED_IDENT_COUNT`, `BUSTER_WF_BAKED_MACRO_COUNT`, `BUSTER_WF_BAKED_PP_PARAM_USED`, `BUSTER_WF_BAKED_PP_TOK_USED`
- c_wavefront_predefs_baked.h, used by pp in cc opt wf b1-test: `BUSTER_WF_BAKED_BLOOM_COUNT`

### predefs: tables

- c_wavefront_predefs_baked.h, used by pp in cc opt wf b1-test: `wf_baked_bloom_idx`, `wf_baked_bloom_val`, `wf_baked_f64_kind`, `wf_baked_f64_ld_hi`,
  `wf_baked_f64_pool`, `wf_baked_i64_is_ll`, `wf_baked_i64_pool`, `wf_baked_i64_type`, `wf_baked_is_defined_bits`, `wf_baked_pp_param_ids`,
  `wf_baked_pp_tok_data`, `wf_baked_pp_tok_flags`, `wf_baked_pp_tok_kind`, `wf_baked_pp_tok_len`
- c_wavefront_predefs_baked.h, used by unit in cc opt wf b1-test: `wf_baked_arr1_raw`, `wf_baked_binds`, `wf_baked_ident_str_len`,
  `wf_baked_ident_str_off`, `wf_baked_is_macro_bits`, `wf_baked_str_pool`, `wf_baked_struct1_raw`
- c_wavefront_predefs_baked.h, used by pp unit in cc opt wf b1-test: `wf_baked_macro_def_hash`, `wf_baked_macro_of_ident`, `wf_baked_macros_raw`
- c_wavefront_predefs_baked.h, used by intern in cc opt wf b1-test: `wf_baked_id_ht`

## numeral

5 functions, 9 inline functions, 1 type, 12 fields, 4 enumerators, 3 macros, 1 table.

### numeral: functions

- c_wavefront_lex.c, used by intern pp in cc opt cxx wf b1-test: `wf_num_diagnose_cold`, `wf_parse_float_spelling_cold`
- c_wavefront_lex.c, used by intern pp lower in cc opt cxx wf b1-test: `wf_parse_float_literal`
- c_wavefront_lex.c, used by pp in cc opt cxx wf b1-test: `wf_parse_int_slow`
- c_wavefront_lex.c, used by pp lower in cc opt cxx wf b1-test: `wf_diagnose_numeric_cold`

### numeral: inline functions

- c_wavefront_base.h, used by constant lower in cc opt cxx wf b1-test: `wf_f64_literal_type`
- c_wavefront_base.h, used by lower in cc opt cxx wf b1-test: `wf_f64_literal_is_zero`
- c_wavefront_base.h, used by pp in cc opt cxx wf b1-test: `wf_f64_literal_ldouble`
- c_wavefront_base.h, used by pp constant lower in cc opt cxx wf b1-test: `wf_f64_literal_float128`
- c_wavefront_lex.c, used by intern in cc opt cxx wf b1-test: `wf_imaginary_suffix`
- c_wavefront_lex.c, used by intern pp lower in cc opt cxx wf b1-test: `wf_pp_number_is_imaginary`
- c_wavefront_lex.c, used by scan intern lex cxx_text in cc opt cxx wf b1-test: `wf_num_is_sign`
- c_wavefront_lex.c, used by scan intern pp lex in cc opt cxx wf b1-test: `wf_parse_int_3p_fast`
- c_wavefront_lex.c, used by scan pp lex in cc opt cxx wf b1-test: `wf_num_digit`

### numeral: types

- c_wavefront_lex.c, used by intern pp in cc opt cxx wf b1-test: `WfNumDiag`

### numeral: fields

- c_wavefront_base.h, used by intern pp constant lower unit preamble b1 cxx_print in cc opt cxx wf b1-test: `WfEngine.f64_kind`, `WfEngine.f64_ld_hi`
- c_wavefront_base.h, used by unit in cc opt cxx wf b1-test: `WfEngine.f128_lit_cap`, `WfEngine.f128_lit_pool`
- c_wavefront_base.h, used by intern pp constant lower unit preamble trace b1 in cc opt cxx wf b1-test: `WfEngine.f64_count`
- c_wavefront_base.h, used by intern pp constant lower unit preamble trace b1 cxx_print in cc opt cxx wf b1-test: `WfEngine.f64_pool`
- c_wavefront_base.h, used by intern pp unit preamble in cc opt cxx wf b1-test: `WfEngine.f64_src`
- c_wavefront_base.h, used by scan intern pp constant lower unit preamble b1 cxx_print in cc opt cxx wf b1-test: `WfEngine.i64_type`
- c_wavefront_base.h, used by scan intern pp constant lower unit preamble trace capture b1 in cc opt cxx wf b1-test: `WfEngine.i64_count`
- c_wavefront_base.h, used by scan intern pp constant lower unit preamble trace capture b1 cxx_print in cc opt cxx wf b1-test: `WfEngine.i64_pool`
- c_wavefront_base.h, used by scan intern pp lower unit preamble cxx_print in cc opt cxx wf b1-test: `WfEngine.i64_is_ll`
- c_wavefront_base.h, used by scan intern pp unit preamble in cc opt cxx wf b1-test: `WfEngine.i64_src`

### numeral: enumerators

- c_wavefront_base.h, used by pp constant lower b1 cxx_print in cc opt cxx wf b1-test: `WF_FLOAT_LIT_FLOAT128`, `WF_FLOAT_LIT_LONG_DOUBLE`
- c_wavefront_base.h, used by intern pp lower b1 in cc opt cxx wf b1-test: `WF_FLOAT_LIT_DOUBLE`
- c_wavefront_base.h, used by pp lower b1 in cc opt cxx wf b1-test: `WF_FLOAT_LIT_FLOAT`

### numeral: macros

- c_wavefront_base.h, used by intern pp unit preamble in cc opt cxx wf b1-test: `BUSTER_WF_MAX_F64_POOL`
- c_wavefront_base.h, used by scan intern pp unit preamble in cc opt cxx wf b1-test: `BUSTER_WF_MAX_I64_POOL`
- c_wavefront_lex.c, used by lower in cc opt cxx wf b1-test: `BUSTER_WF_FLOAT_SPELLING_MAX`

### numeral: tables

- c_wavefront_lex.c, used by scan intern pp lex cxx_text in cc opt cxx wf b1-test: `wf_hex_lut`

## scan

15 functions, 31 inline functions, 3 types, 7 fields, 11 macros, 6 tables.

### scan: functions

- c_wavefront_lex.c, used by pp lex in cc opt cxx wf b1-test: `wf_char_const_cold`, `wf_char_const_tok_src_cold`, `wf_comment_spliced_star_cold`,
  `wf_pp_name_starts_cold`, `wf_skip_hash_gap_cold`, `wf_skip_htab_simd16`, `wf_spl_literal`
- c_wavefront_lex.c, used by intern in cc opt cxx wf b1-test: `wf_num_head_cold`
- c_wavefront_lex.c, used by intern pp in cc opt cxx wf b1-test: `wf_num_end`
- c_wavefront_lex.c, used by lex in cc opt cxx wf b1-test: `wf_lex_to_hash_cold`
- c_wavefront_lex.c, used by pp in cc opt cxx wf b1-test: `wf_pp_tail_is_ws_or_comment`
- c_wavefront_lex.c, used by pp lex cxx_text in cc opt cxx wf b1-test: `wf_num_covers_cold`
- c_wavefront_lower.c, used by lower in cc opt cxx wf b1-test: `wf_unescape_ucn_narrow_cold`, `wf_unescape_wide_cold`
- c_wavefront_lower.c, used by pp lower in cc opt cxx wf b1-test: `wf_unescape_str_cold`

### scan: inline functions

- c_wavefront_base.h, used by pp in cc opt cxx wf b1-test: `wf_lit_src_at`, `wf_lit_src_get`, `wf_tok_is_stray`
- c_wavefront_base.h, used by intern pp in cc opt cxx wf b1-test: `wf_lit_src_put`
- c_wavefront_base.h, used by pp lex in cc opt cxx wf b1-test: `wf_is_control_stray`
- c_wavefront_base.h, used by pp lex lower in cc opt cxx wf b1-test: `wf_stray_reason`
- c_wavefront_base.h, used by pp unit preamble in cc opt cxx wf b1-test: `wf_source_bom_len`
- c_wavefront_lex.c, used by pp lex in cc opt cxx wf b1-test: `wf_after_splices`, `wf_classify_define_le64`, `wf_if_ident_end`, `wf_if_ws_run_end`,
  `wf_line_has_unclosed_bc`, `wf_name_mark_mask`, `wf_newline_maybe_escaped`, `wf_pp_line_ends`, `wf_punct_tok_len`, `wf_scan_char`,
  `wf_scan_string_src`, `wf_spl_len`, `wf_star_or_newline`
- c_wavefront_lex.c, used by lex in cc opt cxx wf b1-test: `wf_escaped_mask_fast`, `wf_tail_mask_ws_or_cmt`
- c_wavefront_lex.c, used by pp in cc opt cxx wf b1-test: `wf_skip_events`, `wf_skip_hash_line_start`
- c_wavefront_lex.c, used by intern in cc opt cxx wf b1-test: `wf_tile_word_end`
- c_wavefront_lex.c, used by intern lex in cc opt cxx wf b1-test: `wf_is_word_byte`
- c_wavefront_lex.c, used by intern pp lex in cc opt cxx wf b1-test: `wf_spl_skip_back`
- c_wavefront_lex.c, used by pp lex capture in cc opt cxx wf b1-test: `wf_pp_skip_ws`
- c_wavefront_lex.c, used by pp lex cxx_text in cc opt cxx wf b1-test: `wf_spl_skip`
- c_wavefront_lex.c, used by pp lex lower b1 cxx_text cxx_print in cc opt cxx wf b1-test: `wf_scan_string`
- c_wavefront_lex.c, used by pp lex preamble in cc opt cxx wf b1-test: `wf_newline_escaped`

### scan: types

- c_wavefront_lex.c, used by pp lex in cc opt cxx wf b1-test: `WfCharConst`, `WfSplLiteral`
- c_wavefront_lex.c, used by pp in cc opt cxx wf b1-test: `WfSkipLine`

### scan: fields

- c_wavefront_lex.c, used by pp in cc opt cxx wf b1-test: `WfCharConst.end`, `WfCharConst.ty`, `WfCharConst.value`
- c_wavefront_lex.c, used by pp lex in cc opt cxx wf b1-test: `WfSplLiteral.end`, `WfSplLiteral.last`, `WfSplLiteral.open`
- c_wavefront_lex.c, used by lex in cc opt cxx wf b1-test: `WfSplLiteral.cut`

### scan: macros

- c_wavefront_lex.c, used by pp in cc opt cxx wf b1-test: `BUSTER_WF_CHAR_BAD`, `BUSTER_WF_DEF_BATCH_MAX`, `BUSTER_WF_DEF_KIND_FULL`,
  `BUSTER_WF_DEF_KIND_LAZY`, `BUSTER_WF_SKIP_LINE_AT`
- c_wavefront_lex.c, used by lex in cc opt cxx wf b1-test: `BUSTER_WF_SPL_BLANK`, `BUSTER_WF_SPL_DIGIT`, `BUSTER_WF_SPL_EXP`, `BUSTER_WF_SPL_WORD`
- c_wavefront_lex.c, used by pp lex in cc opt cxx wf b1-test: `BUSTER_WF_DEF_KIND_EMPTY`, `BUSTER_WF_DEF_KIND_INT`

### scan: tables

- c_wavefront_lex.c, used by lex in cc opt cxx wf b1-test: `wf_char3_mid_lut`, `wf_spl_cls`
- c_wavefront_lex.c, used by cxx_tape in cxx: `wf_char_esc_lut`
- c_wavefront_lex.c, used by intern lex b1 cxx_tape cxx_index in cc opt cxx wf b1-test: `wf_iota64`
- c_wavefront_lex.c, used by intern pp lex preamble cxx_text in cc opt cxx wf b1-test: `wf_ident_char_lut`
- c_wavefront_lex.c, used by pp in cc opt cxx wf b1-test: `wf_nl_tail_lut`

## intern

17 functions, 44 inline functions, 4 types, 65 fields, 9 enumerators, 17 macros, 2 tables.

### intern: functions

- c_wavefront.c, used by lower unit in cc opt cxx wf b1-test: `wf_grow_str_pool_cold`
- c_wavefront.c, used by unit in cc opt cxx wf b1-test: `wf_grow_ident_tables_cold`
- c_wavefront_base.h, used by object lower in cc opt cxx wf b1-test: `wf_fail_ident_cold`
- c_wavefront_intern.c, used by pp in cc opt cxx wf b1-test: `wf_hash_gt64_cold`, `wf_intern_l2`, `wf_lookup_ident_ro_hash`,
  `wf_t1_intern_24_entry_cold`, `wf_t1_lookup_ro`, `wf_t1_update_kind`, `wf_t1s_intern_8_cold`, `wf_t1s_lookup_ro`, `wf_t1s_update_kind`
- c_wavefront_intern.c, used by unit in cc opt cxx wf b1-test: `wf_intern_tile`, `wf_populate_t1_l2_from_pool_cold`
- c_wavefront_intern.c, used by lower capture in cc opt cxx wf b1-test: `wf_intern_str_cold`
- c_wavefront_intern.c, used by pp unit in cc opt cxx wf b1-test: `wf_tile_record_dyn_line_cold`
- c_wavefront_intern.c, used by pp unit cxx_text in cc opt cxx wf b1-test: `wf_caches_install_baked`

### intern: inline functions

- c_wavefront_base.h, used by lower in cc opt cxx wf b1-test: `wf_note_ident_vis`, `wf_set_bind_inline`, `wf_set_tag_struct_id`,
  `wf_tag_enum_type_value`, `wf_tag_pack_enum`, `wf_tag_pack_struct`, `wf_update_bind_quiet`
- c_wavefront_base.h, used by lower capture in cc opt cxx wf b1-test: `wf_set_fn_proto_idx`, `wf_tag_struct_sid_value`
- c_wavefront_base.h, used by lower preamble in cc opt cxx wf b1-test: `wf_set_asm_off`, `wf_set_ty_extra_full`
- c_wavefront_base.h, used by object lower in cc opt cxx wf b1-test: `wf_ident_vis_get`, `wf_set_ident_sym_idx`
- c_wavefront_base.h, used by capture b1 in opt b1-test: `wf_tag_struct_sid`
- c_wavefront_base.h, used by lower b1 in cc opt cxx wf b1-test: `wf_set_ty_extra`
- c_wavefront_base.h, used by object pp lower unit preamble trace capture b1 codegen opt cxx_tape cxx_print in cc opt cxx wf b1-test: `wf_ident_ptr`
- c_wavefront_base.h, used by pp in cc opt cxx wf b1-test: `wf_pp_mac_fast_id_clear_slot`
- c_wavefront_base.h, used by pp lower unit b1 in cc opt cxx wf b1-test: `wf_bind_sym`
- c_wavefront_base.h, used by pp lower unit capture b1 codegen opt in cc opt cxx wf b1-test: `wf_set_bind`
- c_wavefront_intern.c, used by pp in cc opt cxx wf b1-test: `wf_h64_to_l2`, `wf_hash_bytes64`, `wf_intern_len_hash`, `wf_load_key24_safe`,
  `wf_load_key24_src`, `wf_load_key8_safe`, `wf_load_key8_src`, `wf_t1_hash24_ymm`, `wf_t1_store_kind`, `wf_t1l_evict_zmm`, `wf_t1l_hash_zmm`,
  `wf_t1l_install_zmm`, `wf_t1s_hash8`
- c_wavefront_intern.c, used by pp preamble in cc opt cxx wf b1-test: `wf_lookup_ident_ro_len_hash`, `wf_pre_bloom_add`, `wf_pre_name_hash`
- c_wavefront_intern.c, used by pp cxx_text in cc opt cxx wf b1-test: `wf_bloom_mask`, `wf_bloom_word`
- c_wavefront_intern.c, used by pp lower unit cxx_text in cc opt cxx wf b1-test: `wf_intern_one`
- c_wavefront_intern.c, used by pp unit in cc opt cxx wf b1-test: `wf_kw_kind_for_eng`
- c_wavefront_intern.c, used by pp unit cxx_text in cc opt cxx wf b1-test: `wf_hash_24_u32`
- c_wavefront_intern.c, used by pp unit preamble in cc opt cxx wf b1-test: `wf_pre_mark_cap_id`
- c_wavefront_intern.c, used by pp unit preamble cxx_text in cc opt cxx wf b1-test: `wf_hash_long`
- c_wavefront_intern.c, used by preamble in cc opt cxx wf b1-test: `wf_pre_bloom_has`
- c_wavefront_intern.c, used by unit cxx_text in cc opt cxx wf b1-test: `wf_bake_ident`

### intern: types

- c_wavefront_base.h, used by unit in cc opt cxx wf b1-test: `WfL2Set`, `WfT1LongEntry`, `WfT1Set`, `WfT1Set8`

### intern: fields

- c_wavefront_base.h, used by pp in cc opt cxx wf b1-test: `WfMacFast.aux`, `WfMacFast.fast_tag`, `WfMacFast.tok_data`, `WfMacFast.tok_kind`,
  `WfT1Entry.data`, `WfT1Entry.gen`, `WfT1Entry.kind`, `WfT1LongEntry.data`, `WfT1LongEntry.kind`, `WfT1Set.w`, `WfT1Set8.dk`, `WfT1Set8.k`
- c_wavefront_base.h, used by pp unit in cc opt cxx wf b1-test: `WfEngine.ident_str_off`, `WfEngine.l2_idents`, `WfEngine.t1_grow_limit`,
  `WfEngine.t1_long`, `WfEngine.t1_mask`, `WfEngine.t1_sets`, `WfEngine.t1_used`, `WfEngine.t1l_mask`, `WfEngine.t1s_mask`, `WfEngine.t1s_sets`,
  `WfEngine.t1s_shift`
- c_wavefront_base.h, used by unit in cc opt cxx wf b1-test: `WfEngine.l2_dirty_count`, `WfEngine.l2_dirty_sets`, `WfEngine.t1_heap`,
  `WfEngine.t1_heap_bytes`, `WfEngine.t1_shift`, `WfEngine.t1s_dirty_count`, `WfEngine.t1s_dirty_sets`, `WfEngine.t1s_grow_limit`,
  `WfEngine.t1s_heap`, `WfEngine.t1s_heap_bytes`, `WfEngine.t1s_used`
- c_wavefront_base.h, used by pp unit preamble in cc opt cxx wf b1-test: `WfEngine.has_macros`, `WfEngine.id_lazy_mode`, `WfEngine.ident_mac_ver`,
  `WfEngine.is_macro_bits`, `WfEngine.mac_fast_id`, `WfEngine.macro_of_ident`, `WfEngine.t1_gen`
- c_wavefront_base.h, used by lower unit preamble in cc opt cxx wf b1-test: `WfEngine.bind_dirty_count`, `WfEngine.bind_dirty_ids`,
  `WfEngine.tag_dirty_count`, `WfEngine.tag_dirty_ids`, `WfEngine.ty_extra_dirty_count`, `WfEngine.ty_extra_dirty_ids`
- c_wavefront_base.h, used by unit preamble in cc opt cxx wf b1-test: `WfEngine.asm_dirty_count`, `WfEngine.asm_dirty_ids`,
  `WfEngine.sym_dirty_count`, `WfEngine.sym_dirty_ids`
- c_wavefront_base.h, used by lower unit preamble capture b1 in cc opt cxx wf b1-test: `WfEngine.fn_proto_idx`, `WfEngine.tag_struct_id`
- c_wavefront_base.h, used by lower unit b1 in cc opt cxx wf b1-test: `WfEngine.main_ident_id`
- c_wavefront_base.h, used by lower unit preamble trace capture b1 codegen opt in cc opt cxx wf b1-test: `WfEngine.binds`
- c_wavefront_base.h, used by object lower unit preamble in cc opt cxx wf b1-test: `WfEngine.ident_asm_off`
- c_wavefront_base.h, used by object lower unit preamble b1 in cc opt cxx wf b1-test: `WfEngine.asm_str_top`
- c_wavefront_base.h, used by object lower unit preamble capture b1 in cc opt cxx wf b1-test: `WfEngine.ident_ty_extra`
- c_wavefront_base.h, used by object lower unit preamble trace b1 codegen opt in cc opt cxx wf b1-test: `WfEngine.ident_sym_idx`
- c_wavefront_base.h, used by object pp lower unit b1 in cc opt cxx wf b1-test: `WfEngine.str_pool`
- c_wavefront_base.h, used by object pp lower unit preamble b1 in cc opt cxx wf b1-test: `WfEngine.str_pool_used`
- c_wavefront_base.h, used by object pp lower unit preamble trace capture b1 codegen opt cxx_tape cxx_print in cc opt cxx wf b1-test:
  `WfEngine.ident_str_len`
- c_wavefront_base.h, used by pp lower unit preamble in cc opt cxx wf b1-test: `WfEngine.str_pool_cap`
- c_wavefront_base.h, used by pp lower unit preamble trace capture b1 codegen cxx_index in cc opt cxx wf b1-test: `WfEngine.ident_count`
- c_wavefront_base.h, used by pp unit capture in cc opt cxx wf b1-test: `WfEngine.ident_cap`

### intern: enumerators

- c_wavefront_base.h, used by lower capture b1 in cc opt cxx wf b1-test: `WF_SYM_GLOBAL_BSS`, `WF_SYM_GLOBAL_DATA`, `WF_SYM_GLOBAL_RODATA`,
  `WF_SYM_TLS`
- c_wavefront_base.h, used by lower in cc opt cxx wf b1-test: `WF_SYM_VLA`
- c_wavefront_base.h, used by lower trace in cc opt cxx wf b1-test: `WF_SYM_NONE`
- c_wavefront_base.h, used by lower trace capture b1 in cc opt cxx wf b1-test: `WF_SYM_FUNC`
- c_wavefront_base.h, used by lower unit in cc opt cxx wf b1-test: `WF_SYM_ENUM_CONST`
- c_wavefront_base.h, used by pp lower unit trace capture b1 in cc opt cxx wf b1-test: `WF_SYM_TYPEDEF`

### intern: macros

- c_wavefront_base.h, used by unit in cc opt cxx wf b1-test: `BUSTER_WF_L2_SETS`, `BUSTER_WF_T1L_SIZE`, `BUSTER_WF_T1L_UNITY_SIZE`,
  `BUSTER_WF_T1S_DEFAULT_SHIFT`, `BUSTER_WF_T1S_UNITY_SHIFT`, `BUSTER_WF_T1_DEFAULT_SHIFT`, `BUSTER_WF_T1_GROW_PCT`, `BUSTER_WF_T1_UNITY_SHIFT`
- c_wavefront_base.h, used by lower in cc opt cxx wf b1-test: `BUSTER_WF_ATOMIC_KW_ID`, `BUSTER_WF_IDENT_VIS_SHIFT`, `BUSTER_WF_TAG_ENUM_BIT`
- c_wavefront_base.h, used by pp in cc opt cxx wf b1-test: `BUSTER_WF_ASM_KW_ID`, `BUSTER_WF_L2_MASK`
- c_wavefront_base.h, used by object lower b1 in cc opt cxx wf b1-test: `BUSTER_WF_IDENT_WEAK_BIT`
- c_wavefront_base.h, used by object pp lower b1 in cc opt cxx wf b1-test: `BUSTER_WF_IDENT_SRC_BIT`
- c_wavefront_base.h, used by pp lower b1 in cc opt cxx wf b1-test: `BUSTER_WF_AUTO_TYPE_KW_ID`
- c_wavefront_base.h, used by pp unit in cc opt wf b1-test: `BUSTER_WF_KW_COUNT`

### intern: tables

- c_wavefront_intern.c, used by pp in cc opt cxx wf b1-test: `wf_len_mask24`
- c_wavefront_intern.c, used by unit in cc opt wf b1-test: `wf_keywords`

## object

14 functions, 14 inline functions, 1 type, 108 fields, 16 macros.

### object: functions

- c_wavefront.c, used by encode unit codegen in cc opt cxx wf b1-test: `wf_grow_relocs_cold`
- c_wavefront.c, used by lower unit in cc opt cxx wf b1-test: `wf_grow_syms_cold`
- c_wavefront.c, used by unit in cc opt cxx wf b1-test: `wf_grow_data_relocs_cold`
- c_wavefront_encode.c, used by lower in cc opt cxx wf b1-test: `wf_clear_data_reloc_cold`, `wf_data_reloc_index_ready_cold`,
  `wf_data_reloc_remove_cold`, `wf_label_data_add_cold`, `wf_label_data_drop_cold`
- c_wavefront_encode.c, used by encode codegen in cc opt cxx wf b1-test: `wf_elf_map_grow_text_cold`
- c_wavefront_encode.c, used by encode lower in cc opt cxx wf b1-test: `wf_fn_align_of_cold`
- c_wavefront_encode.c, used by entry in cc opt: `wf_elf_map_begin_cold`
- c_wavefront_encode.c, used by lower codegen in cc opt cxx wf b1-test: `wf_add_data_reloc_cold`
- c_wavefront_encode.c, used by unit in cc opt wf b1-test: `wf_build_elf`
- c_wavefront_encode.c, used by unit preamble cli entry in cc opt cxx wf b1-test: `wf_elf_map_abort_cold`

### object: inline functions

- c_wavefront_base.h, used by lower in cc opt cxx wf b1-test: `wf_section_end`, `wf_sym_set_vis`, `wf_sym_vis`
- c_wavefront_base.h, used by lower codegen in cc opt cxx wf b1-test: `wf_sym_set_type`
- c_wavefront_base.h, used by unit b1 codegen in opt wf b1-test: `wf_sym_type`
- c_wavefront_encode.c, used by unit in cc opt cxx wf b1-test: `wf_elf_data_offset`, `wf_elf_rodata_offset`, `wf_elf_section_direct`,
  `wf_elf_tdata_offset`
- c_wavefront_encode.c, used by lower in cc opt cxx wf b1-test: `wf_data_reloc_in_word`, `wf_data_reloc_index_drop`, `wf_label_data_ahead`
- c_wavefront_encode.c, used by lower codegen in cc opt cxx wf b1-test: `wf_add_sym_id`
- c_wavefront_encode.c, used by lower unit preamble b1 in cc opt cxx wf b1-test: `wf_data_reloc_index_cut`

### object: types

- c_wavefront_base.h, used by encode lower unit b1 codegen in cc opt cxx wf b1-test: `WfObjReloc`

### object: fields

- c_wavefront_base.h, used by lower in cc opt cxx wf b1-test: `WfInitFn.is_fini`, `WfInitFn.name_id`, `WfInitFn.prio`, `WfInitSection.reloc_cap`,
  `WfInitSection.used`, `WfObjSym.type`, `WfSecObj.align`, `WfSecObj.by_sym`, `WfSecObj.id`, `WfSecObj.sec_id`, `WfSymAlias.alias_id`,
  `WfSymAlias.bind`, `WfSymAlias.is_ifunc`, `WfSymAlias.kind`, `WfSymAlias.vis`
- c_wavefront_base.h, used by unit in cc opt cxx wf b1-test: `WfEngine.data_reloc_index`, `WfEngine.elf_data_off`, `WfEngine.elf_map_built`,
  `WfEngine.elf_map_cap`, `WfEngine.elf_map_file_size`, `WfEngine.elf_map_keep_alive`, `WfEngine.elf_map_mapped_end`, `WfEngine.elf_map_oversized`,
  `WfEngine.elf_map_path`, `WfEngine.elf_map_pop_end`, `WfEngine.elf_out`, `WfEngine.elf_out_cap`, `WfEngine.elf_slab_out`, `WfEngine.sym_remap`
- c_wavefront_base.h, used by encode lower in cc opt cxx wf b1-test: `WfEngine.label_data_fixups`, `WfEngine.tls_relocs`, `WfLabelDataFixup.add`,
  `WfLabelDataFixup.data_off`, `WfLabelDataFixup.data_reloc_idx`, `WfLabelDataFixup.is_tls`, `WfLabelDataFixup.is_unsigned`,
  `WfLabelDataFixup.label_a`, `WfLabelDataFixup.label_b`, `WfLabelDataFixup.width`
- c_wavefront_base.h, used by lower unit preamble in cc opt cxx wf b1-test: `WfEngine.attr_weak_count`, `WfEngine.data_reloc_from`,
  `WfEngine.data_reloc_looks`, `WfEngine.init_fn_count`, `WfEngine.local_sym_count`, `WfEngine.realign_fn_count`, `WfEngine.sec_obj_count`,
  `WfEngine.text_align`, `WfInitSection.reloc_max_off`
- c_wavefront_base.h, used by lower unit preamble b1 codegen in cc opt cxx wf b1-test: `WfEngine.bss_used`, `WfEngine.data_align`,
  `WfEngine.data_used`, `WfEngine.rodata`, `WfEngine.rodata_align`, `WfEngine.rodata_used`, `WfEngine.sym_count`, `WfEngine.tdata_used`
- c_wavefront_base.h, used by encode lower b1 codegen in cc opt cxx wf b1-test: `WfObjReloc.addend`, `WfObjReloc.offset`, `WfObjSym.size`,
  `WfObjSym.value`
- c_wavefront_base.h, used by lower preamble in cc opt cxx wf b1-test: `WfEngine.fn_align_ids`, `WfEngine.fn_align_vals`, `WfEngine.init_fns`,
  `WfEngine.sec_objs`
- c_wavefront_base.h, used by lower unit in cc opt cxx wf b1-test: `WfEngine.data_reloc_cap`, `WfEngine.sym_cap`, `WfInitSection.cap`,
  `WfInitSection.sec`
- c_wavefront_base.h, used by lower unit preamble codegen in cc opt cxx wf b1-test: `WfEngine.bss_align`, `WfEngine.tbss_align`, `WfEngine.tbss_used`,
  `WfEngine.tdata_align`
- c_wavefront_base.h, used by lower b1 in cc opt cxx wf b1-test: `WfEngine.pragma_weak_ids`, `WfObjSym.bind`, `WfObjSym.name_off`
- c_wavefront_base.h, used by encode unit codegen in cc opt cxx wf b1-test: `WfEngine.reloc_cap`, `WfEngine.text_cap`
- c_wavefront_base.h, used by lower opt in cc opt cxx wf b1-test: `WfEngine.sym_aliases`, `WfSymAlias.target_id`
- c_wavefront_base.h, used by lower unit preamble b1 opt in cc opt cxx wf b1-test: `WfEngine.data_reloc_count`, `WfInitSection.reloc_count`
- c_wavefront_base.h, used by unit preamble in cc opt cxx wf b1-test: `WfEngine.elf_map_fd`, `WfEngine.elf_out_size`
- c_wavefront_base.h, used by encode in cc opt cxx wf b1-test: `WfEngine.tls_reloc_cap`
- c_wavefront_base.h, used by encode lex lower unit preamble b1 codegen in cc opt cxx wf b1-test: `WfEngine.data_sec`
- c_wavefront_base.h, used by encode lower b1 codegen opt in cc opt cxx wf b1-test: `WfObjReloc.sym_idx`
- c_wavefront_base.h, used by encode lower b1 opt in cc opt cxx wf b1-test: `WfInitSection.relocs`
- c_wavefront_base.h, used by encode lower codegen in cc opt cxx wf b1-test: `WfObjReloc.type`
- c_wavefront_base.h, used by encode lower unit b1 opt in cc opt cxx wf b1-test: `WfEngine.data_relocs`
- c_wavefront_base.h, used by encode lower unit codegen in cc opt cxx wf b1-test: `WfEngine.text`
- c_wavefront_base.h, used by encode lower unit codegen opt in cc opt cxx wf b1-test: `WfEngine.relocs`
- c_wavefront_base.h, used by encode lower unit preamble in cc opt cxx wf b1-test: `WfEngine.label_data_fixup_count`
- c_wavefront_base.h, used by encode lower unit preamble b1 in cc opt cxx wf b1-test: `WfEngine.tls_reloc_count`
- c_wavefront_base.h, used by encode lower unit preamble b1 codegen in cc opt cxx wf b1-test: `WfEngine.tdata`
- c_wavefront_base.h, used by encode lower unit preamble b1 codegen opt in cc opt cxx wf b1-test: `WfEngine.syms`
- c_wavefront_base.h, used by encode lower unit preamble b1 opt in cc opt cxx wf b1-test: `WfEngine.init_other`
- c_wavefront_base.h, used by encode lower unit preamble codegen in cc opt cxx wf b1-test: `WfEngine.text_used`
- c_wavefront_base.h, used by encode lower unit preamble codegen opt in cc opt cxx wf b1-test: `WfEngine.reloc_count`
- c_wavefront_base.h, used by entry in cc opt: `WfEngine.elf_direct_data`
- c_wavefront_base.h, used by lex lower unit b1 codegen in cc opt cxx wf b1-test: `WfEngine.data_cap`
- c_wavefront_base.h, used by lower b1 opt in cc opt cxx wf b1-test: `WfObjSym.shndx`
- c_wavefront_base.h, used by lower unit b1 in cc opt cxx wf b1-test: `WfEngine.pragma_weak_count`
- c_wavefront_base.h, used by lower unit b1 codegen in cc opt cxx wf b1-test: `WfEngine.rodata_cap`
- c_wavefront_base.h, used by lower unit codegen in cc opt cxx wf b1-test: `WfEngine.tdata_cap`
- c_wavefront_base.h, used by lower unit preamble b1 in cc opt cxx wf b1-test: `WfEngine.data_reloc_max_off`
- c_wavefront_base.h, used by lower unit preamble capture b1 codegen in cc opt cxx wf b1-test: `WfEngine.fn_align_count`
- c_wavefront_base.h, used by lower unit preamble opt in cc opt cxx wf b1-test: `WfEngine.sym_alias_count`
- c_wavefront_base.h, used by unit preamble cli entry in cc opt cxx wf b1-test: `WfEngine.elf_map`

### object: macros

- c_wavefront_base.h, used by lower in cc opt cxx wf b1-test: `BUSTER_WF_ALIAS_FUNC`, `BUSTER_WF_ALIAS_OBJECT`, `BUSTER_WF_ALIAS_TLS`,
  `BUSTER_WF_DATA_RELOC_LOOKS`, `BUSTER_WF_INIT_PRIO_NONE`
- c_wavefront_base.h, used by unit in cc opt cxx wf b1-test: `BUSTER_WF_DATA_CAP`, `BUSTER_WF_DATA_RELOC_WORDS`, `BUSTER_WF_MAX_DATA_RELOCS`
- c_wavefront_base.h, used by encode unit in cc opt cxx wf b1-test: `BUSTER_WF_MAX_RELOCS`
- c_wavefront_base.h, used by unit capture in cc opt cxx wf b1-test: `BUSTER_WF_MAX_SYMS`
- c_wavefront_encode.c, used by lower b1 codegen in cc opt cxx wf b1-test: `BUSTER_WF_SH_BSS`, `BUSTER_WF_SH_DATA`, `BUSTER_WF_SH_TBSS`,
  `BUSTER_WF_SH_TDATA`
- c_wavefront_encode.c, used by encode lower b1 codegen in cc opt cxx wf b1-test: `BUSTER_WF_SH_RODATA`
- c_wavefront_encode.c, used by lower b1 in cc opt cxx wf b1-test: `BUSTER_WF_SH_TEXT`

## encode

7 functions, 7 inline functions, 1 type, 15 fields, 89 enumerators, 10 macros.

### encode: functions

- c_wavefront.c, used by unit in cc opt cxx wf b1-test: `wf_grow_patches_cold`
- c_wavefront_encode.c, used by lower in cc opt cxx wf b1-test: `wf_drain_raw_relocs_cold`, `wf_emit_raw_cold`, `wf_emit_raw_reloc_cold`,
  `wf_encode_flush`
- c_wavefront_encode.c, used by lower capture codegen in cc opt cxx wf b1-test: `wf_place_aligned_fn_cold`
- c_wavefront_encode.c, used by object lower capture codegen in cc opt cxx wf b1-test: `wf_flush_and_patch_tile`

### encode: inline functions

- c_wavefront_base.h, used by lower in cc opt cxx wf b1-test: `wf_mop_pack`
- c_wavefront_encode.c, used by lower in cc opt cxx wf b1-test: `wf_emit_mop_fast`, `wf_emit_raw_u32`, `wf_emit_raw_u64`, `wf_maybe_flush_mops`,
  `wf_mop_put`, `wf_store_mop32`

### encode: types

- c_wavefront_base.h, used by unit in cc opt cxx wf b1-test: `WfBranchPatch`

### encode: fields

- c_wavefront_base.h, used by lower in cc opt cxx wf b1-test: `WfBranchPatch.text_off`, `WfFnSymFixup.end_lbl`, `WfFnSymFixup.start_lbl`
- c_wavefront_base.h, used by lower unit preamble in cc opt cxx wf b1-test: `WfEngine.flush_gen`, `WfEngine.label_count`, `WfEngine.raw_reloc_count`
- c_wavefront_base.h, used by lower codegen in cc opt cxx wf b1-test: `WfEngine.fn_fixups`, `WfFnSymFixup.sym_idx`
- c_wavefront_base.h, used by lower unit in cc opt cxx wf b1-test: `WfEngine.label_off`, `WfEngine.patches`
- c_wavefront_base.h, used by lower unit preamble capture codegen in cc opt cxx wf b1-test: `WfEngine.fn_fixup_count`, `WfEngine.patch_count`
- c_wavefront_base.h, used by lower trace in cc opt cxx wf b1-test: `WfEngine.mops`
- c_wavefront_base.h, used by lower unit preamble trace capture codegen in cc opt cxx wf b1-test: `WfEngine.mop_count`
- c_wavefront_base.h, used by unit in cc opt cxx wf b1-test: `WfEngine.patch_cap`

### encode: enumerators

- c_wavefront_base.h, used by lower in cc opt cxx wf b1-test: `WF_CC_A`, `WF_CC_AE`, `WF_CC_B`, `WF_CC_BE`, `WF_CC_E`, `WF_CC_G`, `WF_CC_GE`,
  `WF_CC_L`, `WF_CC_LE`, `WF_CC_NE`, `WF_MOP_ADD_MEM`, `WF_MOP_ADD_MI8`, `WF_MOP_ADD_RI`, `WF_MOP_ADD_RR`, `WF_MOP_AND_MEM`, `WF_MOP_AND_RI`,
  `WF_MOP_AND_RR`, `WF_MOP_CALL_REG`, `WF_MOP_CALL_REL32`, `WF_MOP_CDQ_IDIV`, `WF_MOP_CMP_MEM`, `WF_MOP_CMP_RI`, `WF_MOP_CMP_RR`, `WF_MOP_IMUL_RI`,
  `WF_MOP_IMUL_RR`, `WF_MOP_LEA_DISP`, `WF_MOP_LEA_RIP`, `WF_MOP_LEA_SIB`, `WF_MOP_LOAD_DISP`, `WF_MOP_LOAD_DISP16S`, `WF_MOP_LOAD_DISP16U`,
  `WF_MOP_LOAD_DISP32S`, `WF_MOP_LOAD_DISP8S`, `WF_MOP_LOAD_DISP8U`, `WF_MOP_MOVSX16_RR`, `WF_MOP_MOVSX8_RR`, `WF_MOP_MOVSXD_RR`,
  `WF_MOP_MOVUPS_STORE`, `WF_MOP_MOVZX16_RR`, `WF_MOP_MOVZX8_RR`, `WF_MOP_MOV_RI32`, `WF_MOP_MOV_RR`, `WF_MOP_NEG_R`, `WF_MOP_NOT_R`, `WF_MOP_OR_MEM`,
  `WF_MOP_OR_RI`, `WF_MOP_OR_RR`, `WF_MOP_POP_R`, `WF_MOP_PUSH_R`, `WF_MOP_SAR_CL`, `WF_MOP_SAR_RI`, `WF_MOP_SETCC`, `WF_MOP_SHL_CL`, `WF_MOP_SHL_RI`,
  `WF_MOP_SHR_CL`, `WF_MOP_SHR_RI`, `WF_MOP_STORE_DISP`, `WF_MOP_STORE_DISP16`, `WF_MOP_STORE_DISP8`, `WF_MOP_SUB_MEM`, `WF_MOP_SUB_RI`,
  `WF_MOP_SUB_RR`, `WF_MOP_TEST_RR`, `WF_MOP_XOR_DIV`, `WF_MOP_XOR_MEM`, `WF_MOP_XOR_RI`, `WF_MOP_XOR_RR`, `WF_REG_R10`, `WF_REG_R11`, `WF_REG_R13`,
  `WF_REG_R14`, `WF_REG_R15`, `WF_REG_R8`, `WF_REG_R9`, `WF_REG_RAX`, `WF_REG_RBP`, `WF_REG_RCX`, `WF_REG_RDI`, `WF_REG_RDX`, `WF_REG_RSI`,
  `WF_REG_RSP`
- c_wavefront_base.h, used by lower trace in cc opt cxx wf b1-test: `WF_MOP_JCC_REL32`, `WF_MOP_JMP_REL32`, `WF_MOP_LABEL`, `WF_MOP_LEAVE_RET`,
  `WF_MOP_NOP`, `WF_REG_R12`, `WF_REG_RBX`
- c_wavefront_base.h, used by trace in wf: `WF_MOP_RET`

### encode: macros

- c_wavefront_base.h, used by lower in cc opt cxx wf b1-test: `BUSTER_WF_FN_LABEL_ROOM`, `BUSTER_WF_MAX_LABELS`, `BUSTER_WF_MOP_FLAG_LABEL`,
  `BUSTER_WF_MOP_FLAG_RELOC`, `BUSTER_WF_MOP_FLUSH_AT`, `BUSTER_WF_MOP_MID_FLUSH_AT`
- c_wavefront_base.h, used by lower trace in cc opt cxx wf b1-test: `BUSTER_WF_MOP_FLAG_BRANCH`, `BUSTER_WF_MOP_FLAG_RAW`
- c_wavefront_base.h, used by lower unit in cc opt cxx wf b1-test: `BUSTER_WF_LABEL_OFF_CAP`, `BUSTER_WF_MAX_PATCHES`

## pp

55 functions, 12 inline functions, 10 types, 172 fields, 5 macros.

### pp: functions

- c_wavefront.c, used by unit in cc opt cxx wf b1-test: `wf_grow_macro_tables_cold`, `wf_grow_pp_bc_cold`, `wf_grow_pp_plan_deps_cold`,
  `wf_grow_pp_tmpls_cold`, `wf_grow_pp_toks_cold`
- c_wavefront.c, used by lex unit in cc opt cxx wf b1-test: `wf_materialize_baked_pp_cold`
- c_wavefront_intern.c, used by lex in cc opt cxx wf b1-test: `wf_define_streak_batch`, `wf_is_macro_defined_src`, `wf_register_define`,
  `wf_register_define_lazy`, `wf_try_get_macro_int_exact`, `wf_unregister_define`
- c_wavefront_intern.c, used by lex preamble in cc opt cxx wf b1-test: `wf_register_define_empty`
- c_wavefront_lex.c, used by lex in cc opt cxx wf b1-test: `wf_hdr_guard_note_cold`, `wf_if_query_cold`
- c_wavefront_pp.c, used by unit in cc opt cxx wf b1-test: `wf_hdr_apply_replay_cold`, `wf_hdr_cont_advance_cold`, `wf_hdr_pool_reset_cold`,
  `wf_hdr_rec_abort_cold`, `wf_hdr_rec_capture_tokens_cold`, `wf_pp_expand_raw_to_tile`, `wf_pp_expand_tile`, `wf_pp_is_directory_cold`,
  `wf_pp_pop_include_cold`, `wf_pp_push_file_by_path_cold`, `wf_pp_resolve_include_cold`, `wf_pp_seed_predefines_cold`
- c_wavefront_pp.c, used by lex in cc opt cxx wf b1-test: `wf_pp_define_full_cold`, `wf_pp_eval_if_cold`, `wf_pp_handle_include_cold`,
  `wf_pp_handle_line_cold`, `wf_pp_handle_pragma_cold`, `wf_pp_if_call_has_form`, `wf_pp_if_name_is_macro`, `wf_pp_if_name_is_operand`,
  `wf_pp_if_name_value`
- c_wavefront_pp.c, used by cxx_text in cxx: `wf_ifx_expand`, `wf_ifx_from_pp`, `wf_ifx_parse_expr`, `wf_src_arena_alloc_cold`,
  `wf_src_arena_copy_literal_cold`, `wf_vfs_arena_alloc_cold`
- c_wavefront_pp.c, used by cxx_print in cxx: `wf_pp_copy_spliced_cold`, `wf_pp_lit_src_end_cold`, `wf_pp_str_prefix_cold`
- c_wavefront_pp.c, used by cxx_tape in cxx: `wf_pp_parse_num_tok_cold`, `wf_pp_spell_lit_value_cold`, `wf_spell_number_cold`
- c_wavefront_pp.c, used by capture in opt b1-test: `wf_pp_define_cstr_line_cold`, `wf_pp_undef_id`
- c_wavefront_pp.c, used by unit preamble in cc opt cxx wf b1-test: `wf_hdr_rec_clear_tables_cold`, `wf_pp_init_sys_dirs_cold`
- c_wavefront_pp.c, used by lower in cc opt cxx wf b1-test: `wf_restore_spelled_ints`
- c_wavefront_pp.c, used by lower cxx_text in cc opt cxx wf b1-test: `wf_pp_spell_tok_cold`
- c_wavefront_pp.c, used by unit cxx_text in cc opt cxx wf b1-test: `wf_src_arena_copy_str_cold`

### pp: inline functions

- c_wavefront_base.h, used by preamble in cc opt cxx wf b1-test: `wf_hdr_ang_put`, `wf_hdr_ino_put`, `wf_note_snap_id`, `wf_note_snap_mid`
- c_wavefront_base.h, used by unit in cc opt wf b1-test: `wf_pp_sync_mac_fast`
- c_wavefront_base.h, used by unit preamble in cc opt cxx wf b1-test: `wf_hdr_ht_clear`
- c_wavefront_intern.c, used by intern in cc opt cxx wf b1-test: `wf_id_needs_dyn_line`
- c_wavefront_pp.c, used by cxx_text in cxx: `wf_ifx_take`, `wf_pp_get_quoted_file`
- c_wavefront_pp.c, used by capture in opt b1-test: `wf_pp_is_ident_cont`
- c_wavefront_pp.c, used by capture codegen cxx_text cxx_index in opt cxx b1-test: `wf_pp_intern_raw`
- c_wavefront_pp.c, used by unit in cc opt cxx wf b1-test: `wf_hdr_rec_resume_check`

### pp: types

- c_wavefront_base.h, used by unit in cc opt cxx wf b1-test: `WfCurDirBloom`, `WfVfsEntry`
- c_wavefront_base.h, used by unit preamble in cc opt cxx wf b1-test: `WfPlanDep`, `WfPpTmpl`
- c_wavefront_base.h, used by lower unit cxx_text cxx_tape in cc opt cxx wf b1-test: `WfPpTok`
- c_wavefront_base.h, used by unit preamble cli in cc opt cxx wf b1-test: `WfHdrCacheEntry`
- c_wavefront_pp.c, used by cxx_text in cxx: `WfIfx`, `WfIfxParse`, `WfIfxTok`, `WfPpVal`

### pp: fields

- c_wavefront_base.h, used by unit preamble in cc opt cxx wf b1-test: `WfEngine.cond_active_cidx`, `WfEngine.cond_active_inc_depth`,
  `WfEngine.cond_ran_mask`, `WfEngine.dep_seen_epoch`, `WfEngine.hdr_ang_count`, `WfEngine.hdr_ang_ht`, `WfEngine.hdr_ang_slots`,
  `WfEngine.hdr_ino_ht`, `WfEngine.hdr_ino_slots`, `WfEngine.hdr_pool`, `WfEngine.hdr_rec`, `WfEngine.hdr_replay_var`, `WfEngine.hdr_vfs_po`,
  `WfEngine.hdr_vfs_seen`, `WfEngine.mac_fast`, `WfEngine.macro_count`, `WfEngine.macro_def_hash`, `WfEngine.macro_flat_dep`,
  `WfEngine.macro_ident_id`, `WfEngine.macro_pdep`, `WfEngine.macros`, `WfEngine.pp_bc`, `WfEngine.pp_bc_cap`, `WfEngine.pp_bc_used`,
  `WfEngine.pp_counter`, `WfEngine.pp_deferred_pos`, `WfEngine.pp_dep_capture_cnt`, `WfEngine.pp_dep_capture_on`, `WfEngine.pp_flat_dep_cap`,
  `WfEngine.pp_flat_dep_used`, `WfEngine.pp_flat_deps`, `WfEngine.pp_has_line_macros`, `WfEngine.pp_hs_cap`, `WfEngine.pp_hs_pool`,
  `WfEngine.pp_hs_used`, `WfEngine.pp_macro_gen`, `WfEngine.pp_macro_sp`, `WfEngine.pp_param_cap`, `WfEngine.pp_param_ids`, `WfEngine.pp_param_used`,
  `WfEngine.pp_plan_dep_bits`, `WfEngine.pp_plan_dep_cap`, `WfEngine.pp_plan_dep_used`, `WfEngine.pp_plan_deps`, `WfEngine.pp_spill_head`,
  `WfEngine.pp_spill_tail`, `WfEngine.pp_tmpl_cap`, `WfEngine.pp_tmpl_used`, `WfEngine.pp_tmpls`, `WfEngine.pp_tok_cap`, `WfEngine.pp_tok_data`,
  `WfEngine.pp_tok_flags`, `WfEngine.pp_tok_kind`, `WfEngine.pp_tok_len`, `WfEngine.pp_tok_used`, `WfEngine.vfs_count`, `WfEngine.vfs_populate`,
  `WfHdrReplayPool.rec_depth`, `WfHdrReplayPool.rec_stack`, `WfIncFrame.quoted_file_len`
- c_wavefront_base.h, used by unit in cc opt cxx wf b1-test: `WfCurDirBloom.dfd`, `WfCurDirBloom.state`, `WfEngine.base_file_ident_id`,
  `WfEngine.counter_ident_id`, `WfEngine.cur_dir_blooms`, `WfEngine.cur_dir_canon_next`, `WfEngine.cur_dir_has_dotdot`, `WfEngine.cur_dir_paths`,
  `WfEngine.date_ident_id`, `WfEngine.defined_ident_id`, `WfEngine.file_ident_id`, `WfEngine.has_extension_id`, `WfEngine.has_include_id`,
  `WfEngine.has_include_next_id`, `WfEngine.inc_cont`, `WfEngine.inc_dir_fds`, `WfEngine.line_ident_id`, `WfEngine.macro_cap`,
  `WfEngine.pp_base_seeded`, `WfEngine.pp_exp_frames`, `WfEngine.pp_predefs_seeded`, `WfEngine.pp_spill`, `WfEngine.pp_spill_cap`,
  `WfEngine.pp_spill_defer_off`, `WfEngine.pp_sys_dirs_inited`, `WfEngine.pp_tmpl_buf`, `WfEngine.pp_work_cap`, `WfEngine.pp_work_in`,
  `WfEngine.pp_work_out`, `WfEngine.time_ident_id`, `WfEngine.va_args_ident_id`, `WfEngine.vfs_entries`, `WfEngine.vfs_floor`,
  `WfEngine.vfs_hole_end`, `WfEngine.vfs_hole_start`, `WfEngine.vfs_ht`, `WfEngine.vfs_inc_hash`, `WfEngine.vfs_inc_print`, `WfEngine.vfs_ino_ht`,
  `WfEngine.vfs_populated`, `WfEngine.vfs_used`, `WfHdrCont.var_plus1`, `WfHdrReplayPool.map_raw`, `WfHdrReplayPool.map_sz`, `WfPpTok.src_off`
- c_wavefront_base.h, used by unit preamble cxx_text in cc opt cxx wf b1-test: `WfEngine.defined_bloom`, `WfEngine.has_defines`,
  `WfEngine.is_defined_bits`, `WfEngine.pp_dyn_unit_bound`, `WfIncFrame.file_path_len`, `WfIncFrame.file_path_off`, `WfIncFrame.line_num`,
  `WfIncFrame.line_off`, `WfIncFrame.saved_pos`, `WfIncFrame.src_end`, `WfIncFrame.src_start`, `WfIncFrame.virt_file_len`, `WfIncFrame.virt_file_off`
- c_wavefront_base.h, used by preamble in cc opt cxx wf b1-test: `WfEngine.cond_ran_du_def_mask`, `WfEngine.cond_ran_du_hash`, `WfEngine.dep_local`,
  `WfEngine.dep_parent`, `WfHdrCacheEntry.dev`, `WfHdrCacheEntry.ino`, `WfHdrCacheEntry.pragma_once`, `WfHdrCacheEntry.req_angled`,
  `WfHdrCacheEntry.req_hash`, `WfHdrCacheEntry.vfs_idx`
- c_wavefront_base.h, used by cli in cc opt cxx wf b1-test: `WfDepExtra.path_len`, `WfDepExtra.path_off`, `WfDepExtra.sys`, `WfHdrCacheEntry.dep_sys`,
  `WfHdrCacheEntry.path_len`, `WfHdrCacheEntry.path_off`
- c_wavefront_base.h, used by lex unit preamble in cc opt cxx wf b1-test: `WfEngine.hdr_rec_active`, `WfEngine.lex_stopped_at_dir`,
  `WfEngine.pp_deferred_macro`, `WfEngine.pp_elif_resume`, `WfEngine.pp_if_counter_stop`
- c_wavefront_base.h, used by unit cxx_text in cc opt cxx wf b1-test: `WfEngine.has_attribute_id`, `WfEngine.has_builtin_id`,
  `WfEngine.has_feature_id`, `WfIncFrame.dir_idx`, `WfIncFrame.hdr_idx`
- c_wavefront_base.h, used by lex unit preamble cxx_text in cc opt cxx wf b1-test: `WfEngine.inc_depth`, `WfEngine.inc_stack`, `WfEngine.pp_if_depth`
- c_wavefront_base.h, used by unit preamble cli in cc opt cxx wf b1-test: `WfEngine.dep_extra_count`, `WfEngine.hdr_cache`, `WfEngine.hdr_cache_count`
- c_wavefront_base.h, used by lex in cc opt cxx wf b1-test: `WfEngine.lex_start_count`, `WfEngine.pp_if_stack`
- c_wavefront_base.h, used by lower unit cxx_text cxx_tape in cc opt cxx wf b1-test: `WfPpTok.data`, `WfPpTok.kind`
- c_wavefront_base.h, used by cxx_text in cxx: `WfPpTok.flags`
- c_wavefront_base.h, used by lex lower unit preamble cxx_text cxx_tape in cc opt cxx wf b1-test: `WfEngine.saw_stray`
- c_wavefront_base.h, used by lex unit in cc opt cxx wf b1-test: `WfEngine.pp_pragma_pending`
- c_wavefront_base.h, used by lex unit cxx_text in cc opt cxx wf b1-test: `WfIncFrame.if_depth_base`
- c_wavefront_base.h, used by lower cxx_text in cc opt cxx wf b1-test: `WfPpTok.len`
- c_wavefront_base.h, used by preamble cli in cc opt cxx wf b1-test: `WfEngine.dep_extra`
- c_wavefront_pp.c, used by cxx_text in cxx: `WfIfx.eng`, `WfIfx.line`, `WfIfx.nhide`, `WfIfx.pbuf_used`, `WfIfx.pool_used`, `WfIfxParse.depth`,
  `WfIfxParse.i`, `WfIfxParse.n`, `WfIfxParse.ok`, `WfIfxParse.t`, `WfPpVal.by_zero`, `WfPpVal.v`

### pp: macros

- c_wavefront_base.h, used by unit in cc opt cxx wf b1-test: `BUSTER_WF_CUR_DIR_PATH_MAX`, `BUSTER_WF_CUR_DIR_SLOTS`, `BUSTER_WF_VFS_HT_SIZE`
- c_wavefront_base.h, used by unit preamble in cc opt cxx wf b1-test: `BUSTER_WF_VFS_ARENA_BASE`
- c_wavefront_pp.c, used by cxx_text in cxx: `BUSTER_WF_IFX_MAX_TOKS`

## lex

1 function, 1 inline function, 1 type, 11 fields.

### lex: functions

- c_wavefront_lex.c, used by unit in cc opt cxx wf b1-test: `wf_lex_tile`

### lex: inline functions

- c_wavefront_lex.c, used by unit in cc opt cxx wf b1-test: `wf_cond_check_eof`

### lex: types

- c_wavefront_base.h, used by lower unit in cc opt cxx wf b1-test: `WfRawBytes`

### lex: fields

- c_wavefront_base.h, used by unit preamble in cc opt cxx wf b1-test: `WfEngine.lex_in_raw_init`, `WfEngine.lex_raw_need_comma`,
  `WfEngine.raw_byte_buf_used`, `WfEngine.raw_bytes_count`
- c_wavefront_base.h, used by lower in cc opt cxx wf b1-test: `WfRawBytes.length`, `WfRawBytes.offset`
- c_wavefront_base.h, used by lower unit in cc opt cxx wf b1-test: `WfEngine.raw_byte_buf`, `WfEngine.raw_bytes`
- c_wavefront_base.h, used by unit in cc opt cxx wf b1-test: `WfEngine.lex_hash_pos`, `WfEngine.raw_byte_buf_cap`
- c_wavefront_base.h, used by unit entry in cc opt cxx wf b1-test: `WfEngine.raw_bytes_cap`

## constant

19 functions, 5 inline functions, 2 types, 17 fields, 34 enumerators, 2 macros.

### constant: functions

- c_wavefront_constant.c, used by lower in cc opt cxx wf b1-test: `wf_const_address_of`, `wf_const_binary`, `wf_const_builtin`, `wf_const_cast`,
  `wf_const_decay`, `wf_const_integer`, `wf_const_literal_integer`, `wf_const_literal_real`, `wf_const_lose`, `wf_const_member`, `wf_const_object`,
  `wf_const_readable`, `wf_const_real`, `wf_const_reason_text`, `wf_const_select`, `wf_const_target`, `wf_const_truth`, `wf_const_unary`,
  `wf_const_unknown`

### constant: inline functions

- c_wavefront_constant.c, used by lower in cc opt cxx wf b1-test: `wf_const_folded`, `wf_const_has_type`, `wf_const_is_number`, `wf_const_known`,
  `wf_const_truth_value`

### constant: types

- c_wavefront_constant.c, used by lower in cc opt cxx wf b1-test: `WfConstReason`
- c_wavefront_constant.c, used by lower b1 in cc opt cxx wf b1-test: `WfConst`

### constant: fields

- c_wavefront_constant.c, used by lower in cc opt cxx wf b1-test: `WfAddress.base`, `WfAddress.offset`, `WfAddress.storage`, `WfConst.address`,
  `WfConst.difference`, `WfConst.facts`, `WfConst.im`, `WfConst.integer`, `WfConst.kind`, `WfConst.label`, `WfConst.minus`, `WfConst.name`,
  `WfConst.offset`, `WfConst.re`, `WfConst.real`, `WfConst.reason`, `WfConst.type`

### constant: enumerators

- c_wavefront_constant.c, used by lower in cc opt cxx wf b1-test: `WF_BASE_FUNCTION`, `WF_BASE_LABEL`, `WF_BASE_NONE`, `WF_BASE_STATIC`,
  `WF_BASE_STRING`, `WF_CONST_ADDRESS`, `WF_CONST_FLOAT`, `WF_CONST_INT`, `WF_CONST_LABEL_DIFFERENCE`, `WF_REASON_ARROW`, `WF_REASON_AUTOMATIC`,
  `WF_REASON_FLOATING_ADDRESS`, `WF_REASON_FLOATING_OBJECT`, `WF_REASON_FLOATING_OPERAND`, `WF_REASON_GENERIC`, `WF_REASON_INCOMPLETE`,
  `WF_REASON_LABEL_PLACE`, `WF_REASON_LITERAL`, `WF_REASON_MALFORMED`, `WF_REASON_MEMBER`, `WF_REASON_NAME`, `WF_REASON_NONE`, `WF_REASON_NOT_LVALUE`,
  `WF_REASON_NOT_POINTER`, `WF_REASON_NO_OBJECT`, `WF_REASON_OBJECT`, `WF_REASON_STRING_END`, `WF_REASON_SUBSCRIPT`, `WF_REASON_SYNTAX`,
  `WF_REASON_THREAD_LOCAL`, `WF_REASON_TOKEN`, `WF_REASON_TOO_DEEP`, `WF_REASON_UNBALANCED`, `WF_REASON_VARIABLE_SIZE`

### constant: macros

- c_wavefront_constant.c, used by lower in cc opt cxx wf b1-test: `BUSTER_WF_FACT_KNOWN`, `BUSTER_WF_FACT_OVERFLOWED`

## lower

98 functions, 70 inline functions, 12 types, 150 fields, 67 enumerators, 29 macros, 1 table.

### lower: functions

- c_wavefront.c, used by unit in cc opt cxx wf b1-test: `wf_grow_inl_cold`, `wf_grow_lazy_protos_cold`, `wf_grow_lazy_toks_cold`
- c_wavefront_c17_cold.c, used by b1 in opt b1-test: `wf_asm_shape_cold`, `wf_attr_aligned_cold`, `wf_cast_invalid_cold`,
  `wf_empty_asm_constraint_cold`, `wf_generic_pick_cold`, `wf_infer_generic_type_cold`, `wf_make_array_type_cold`,
  `wf_parse_abstract_declarator_cold`, `wf_parse_typeof_cold`, `wf_skip_attr_cold`, `wf_transparent_member_cold`, `wf_try_const_expr_cold`,
  `wf_ty_fnptr_fn_bind_cold`, `wf_ty_fnptr_sig_cold`
- c_wavefront_dead_code.c, used by codegen in opt: `wf_obj_mark`, `wf_obj_rewind`
- c_wavefront_lower.c, used by b1 in opt b1-test: `wf_adj_str_len_cold`, `wf_bind_block_proto_cold`, `wf_bind_typedef_cold`,
  `wf_binop_operands_invalid_cold`, `wf_braced_str_elems_cold`, `wf_builtin_check_count_cold`, `wf_builtin_is_vector_cold`, `wf_builtin_type_cold`,
  `wf_call_count_check_cold`, `wf_cast_operand_end_cold`, `wf_check_complete_cold`, `wf_check_jumps_into_cold`, `wf_comma_left_cold`,
  `wf_composite_array_cold`, `wf_count_unsized_elems_cold`, `wf_discard_access_cold`, `wf_eval_const_expr_cold`, `wf_eval_const_expr_typed_cold`,
  `wf_eval_sizeof_size_cold`, `wf_expr_fn_align_cold`, `wf_fail_break_cont_cold`, `wf_fail_expected_semi_cold`, `wf_fail_pp_number_cold`,
  `wf_fail_return_cold`, `wf_fail_undeclared_cold`, `wf_func_name_lookup_cold`, `wf_group_end`, `wf_init_anon_at_cold`, `wf_init_field_after_cold`,
  `wf_init_global_mem_cold`, `wf_init_note`, `wf_init_note_drop_cold`, `wf_init_union_switch_cold`, `wf_list_again_cold`,
  `wf_lower_function_body_fast`, `wf_make_vector_type_cold`, `wf_materialize_fn_proto_cold`, `wf_member_lookup_l2`, `wf_member_of_late_cold`,
  `wf_named_builtin_find_cold`, `wf_parse_atomic_type_spec_cold`, `wf_parse_decl_item_cold`, `wf_parse_enum_body_cold`, `wf_parse_fnptr_type_cold`,
  `wf_parse_struct_spec_cold`, `wf_scan_addr_taken_cold`, `wf_sizeof_struct_cold`, `wf_static_assert_cold`, `wf_str_adj_width`, `wf_str_lit_prefix`,
  `wf_tag_pop_to`, `wf_ty_is_incomplete`, `wf_type_byte_size`, `wf_unary_expr_end_cold`, `wf_unescape_adj_str_cold`, `wf_vec_cmp_result_type_cold`
- c_wavefront_lower.c, used by capture in opt b1-test: `wf_bind_func_plain_fast_cold`, `wf_bind_func_plain_slow_cold`, `wf_bind_func_sig_cold`,
  `wf_lower_function`, `wf_take_body_pragmas_cold`, `wf_undo_resume_scopes`, `wf_undo_suspend_scopes`, `wf_vm_list_cold`
- c_wavefront_lower.c, used by codegen in opt: `wf_finish_func_sym_cold`, `wf_intern_undef_sym_cold`, `wf_tls_init_swap_cold`
- c_wavefront_lower.c, used by unit in cc opt cxx wf b1-test: `wf_emit_referenced_inlines_cold`, `wf_lower_tile`, `wf_place_late_objects_cold`
- c_wavefront_lower.c, used by capture b1 in opt b1-test: `wf_atomic_adjust_type_cold`, `wf_parse_fn_params_cold`
- c_wavefront_lower.c, used by entry in cc opt: `wf_unit_is_unity`
- c_wavefront_lower.c, used by opt in opt b1-test: `wf_name_deferred_fn_cold`
- c_wavefront_lower.c, used by unit capture b1 in cc opt cxx wf b1-test: `wf_structure_tile`
- c_wavefront_lower.c, used by unit cxx_tape in cc opt cxx wf b1-test: `wf_reject_stray_tile_cold`
- c_wavefront_lower.c, used by unit preamble b1 in cc opt cxx wf b1-test: `wf_init_note_rewind`
- c_wavefront_walk_body.c, used by b1 in opt b1-test: `wf_sink_walk_body`
- c_wavefront_walk_expr.c, used by b1 in opt b1-test: `wf_sink_walk_expr`

### lower: inline functions

- c_wavefront_base.h, used by b1 in opt b1-test: `wf_bind_fn_has_plain_sig`, `wf_bind_fn_plain_nparams`, `wf_bind_fn_plain_off`,
  `wf_bind_local_stack`, `wf_ctrl_tag_mark`, `wf_val_pack`
- c_wavefront_base.h, used by capture b1 in opt b1-test: `wf_bind_enum_index`, `wf_bind_fast_imm_i64`, `wf_bind_fn_sig`, `wf_bind_is_enum_const`,
  `wf_tok_is_atomic_kw`
- c_wavefront_base.h, used by trace in wf: `wf_bind_is_local_reg`, `wf_bind_is_local_stack`, `wf_val_is_lval`, `wf_val_is_stack`, `wf_val_reg`
- c_wavefront_base.h, used by trace b1 in opt wf b1-test: `wf_ident_ex`, `wf_val_disp`, `wf_val_is_imm`
- c_wavefront_base.h, used by trace capture b1 in opt wf b1-test: `wf_bind_is_imm`, `wf_val_type`
- c_wavefront_base.h, used by b1 opt in opt b1-test: `wf_bind_fn_needs_extdef`
- c_wavefront_base.h, used by capture in opt b1-test: `wf_bind_func`
- c_wavefront_base.h, used by trace capture in opt wf b1-test: `wf_bind_fn_call_sig`
- c_wavefront_base.h, used by unit preamble in cc opt cxx wf b1-test: `wf_reset_decl_link_attrs`
- c_wavefront_base.h, used by unit trace capture b1 in opt wf b1-test: `wf_bind_sym_kind`
- c_wavefront_c17_cold.c, used by b1 in opt b1-test: `wf_arg_is_member`, `wf_asm_type_class`, `wf_sysv_stack_align`, `wf_sysv_struct_class`,
  `wf_ty_decay_array`
- c_wavefront_lower.c, used by b1 in opt b1-test: `wf_bind_pop_to`, `wf_bind_push`, `wf_bind_td_align`, `wf_builtin_type_is_vector`,
  `wf_check_object_type`, `wf_checks_on`, `wf_composite_array_ty`, `wf_const_is_missing`, `wf_ctrl_push`, `wf_ctrl_push_mark`, `wf_expect`,
  `wf_expect_block_end`, `wf_field_start_bit`, `wf_find_rparen_depth`, `wf_func_name_is_ident`, `wf_init_str_elem_size`, `wf_init_str_pos`,
  `wf_init_value_ends`, `wf_init_whole_str`, `wf_is_addr_taken_fast`, `wf_keyword_builtin`, `wf_kind_run_end`, `wf_leaves_no_read`,
  `wf_member_l1_put`, `wf_member_lookup`, `wf_shuffle_takes`, `wf_spec_ex`, `wf_swap_local_ex`, `wf_switch_case_norm`, `wf_switch_case_unsigned`,
  `wf_switch_range_empty`, `wf_ty_is_vec_cast_int`, `wf_type_align`, `wf_unbound_has_sym`
- c_wavefront_lower.c, used by capture b1 in opt b1-test: `wf_next_bit`, `wf_vec_elem_ty`
- c_wavefront_lower.c, used by capture in opt b1-test: `wf_decl_always_inline_bit`
- c_wavefront_lower.c, used by trace b1 in opt wf b1-test: `wf_ty_is_vector`
- c_wavefront_lower.c, used by type capture b1 in cc opt cxx wf b1-test: `wf_ensure_struct_parsed`

### lower: types

- c_wavefront_base.h, used by unit in cc opt cxx wf b1-test: `WfFnJob`, `WfGInitLevel`, `WfSwitchCase`
- c_wavefront_base.h, used by unit preamble in cc opt cxx wf b1-test: `WfDeferredInline`, `WfLazyProto`
- c_wavefront_base.h, used by b1 in opt b1-test: `WfOffsetofIndex`
- c_wavefront_c17_cold.c, used by b1 in opt b1-test: `WfAsmOp`, `WfEmptyAsmOp`
- c_wavefront_lower.c, used by b1 in opt b1-test: `WfDeclItem`, `WfNamedBuiltin`, `WfNamedBuiltinRow`
- c_wavefront_lower.c, used by capture b1 in opt b1-test: `WfFnParamRes`

### lower: fields

- c_wavefront_base.h, used by unit preamble in cc opt cxx wf b1-test: `WfEngine.always_inline_unit`, `WfEngine.call_leaf_top`,
  `WfEngine.cleanup_base`, `WfEngine.cleanup_count`, `WfEngine.cleanup_fn_active`, `WfEngine.cleanup_save_slot`, `WfEngine.decl_alias_target_id`,
  `WfEngine.decl_is_gnu_inline`, `WfEngine.decl_is_inline`, `WfEngine.decl_is_tls`, `WfEngine.decl_keep_fn`, `WfEngine.decl_vec_size`,
  `WfEngine.expr_cast_top`, `WfEngine.expr_cond_false_lbl`, `WfEngine.expr_ol_top`, `WfEngine.expr_outer_live`, `WfEngine.expr_waits`,
  `WfEngine.fn_local_align`, `WfEngine.has_asm_renames`, `WfEngine.init_rep_count`, `WfEngine.inl_data`, `WfEngine.inl_data_used`,
  `WfEngine.inl_def_count`, `WfEngine.inl_defs`, `WfEngine.inl_kind`, `WfEngine.inl_param_ids`, `WfEngine.inl_param_types`, `WfEngine.inl_param_used`,
  `WfEngine.inl_tok_used`, `WfEngine.lazy_proto_count`, `WfEngine.lazy_tile_used`, `WfEngine.lazy_tok_used`, `WfEngine.pragma_pack_sp`,
  `WfEngine.pragma_visibility`, `WfEngine.pragma_visibility_sp`, `WfEngine.push_bytes`, `WfEngine.qfn_count`, `WfEngine.qfn_pused`,
  `WfEngine.stmt_expr`, `WfEngine.stream_init`, `WfEngine.vm_effects`, `WfEngine.vm_eval`, `WfLazyProto.name_id`, `WfStreamInit.active`
- c_wavefront_base.h, used by b1 in opt b1-test: `WfCtrlFrame.kind`, `WfCtrlFrame.target_bdepth`, `WfCtrlFrame.undo_mark`, `WfEngine.ctrl`,
  `WfEngine.expr_ostk`, `WfEngine.fn_at_bloom`, `WfEngine.fn_nat`, `WfEngine.fn_next_callee`, `WfEngine.init_note_count`, `WfEngine.init_note_inner`,
  `WfEngine.init_self_id`, `WfEngine.init_self_local`, `WfEngine.init_self_off`, `WfEngine.init_self_ty`, `WfEngine.init_whole_hi`,
  `WfEngine.init_whole_lo`, `WfEngine.undo`, `WfEngine.vm_types`, `WfInitFrame.base_off`, `WfInitFrame.seen_hi`, `WfInitFrame.seen_lo`,
  `WfInitFrame.ty`, `WfOffsetofIndex.e`, `WfOffsetofIndex.s`, `WfOffsetofIndex.size`, `WfUndo.ident_id`, `WfUndo.prev`, `WfUndo.prev_ex`,
  `WfUndo.prev_next_callee`
- c_wavefront_base.h, used by unit in cc opt cxx wf b1-test: `WfEngine.always_inline`, `WfEngine.attr_memo_gen`, `WfEngine.ginit`,
  `WfEngine.ginit_top`, `WfEngine.init_notes`, `WfEngine.inl_def_cap`, `WfEngine.inl_param_cap`, `WfEngine.inl_tok_cap`, `WfEngine.lazy_proto_cap`,
  `WfEngine.lazy_tok_cap`, `WfEngine.qfn`, `WfEngine.qfn_pids`, `WfEngine.qfn_ptys`, `WfEngine.spec_td_align`, `WfEngine.switch_cases`,
  `WfEngine.unity_checked`
- c_wavefront_base.h, used by unit preamble capture b1 in cc opt cxx wf b1-test: `WfEngine.carry_brace`, `WfEngine.carry_paren`,
  `WfEngine.enum_const_count`, `WfEngine.enum_const_pool`, `WfEngine.lazy_tok_d`, `WfEngine.lazy_tok_k`, `WfEngine.local_scope_depth`,
  `WfEngine.pragma_pack`, `WfEngine.tag_undo_count`, `WfEngine.vm_params`
- c_wavefront_base.h, used by unit preamble b1 in cc opt cxx wf b1-test: `WfEngine.cur_fn_name_id`, `WfEngine.cur_fn_name_sym`,
  `WfEngine.cur_fn_name_ty`, `WfEngine.decl_attr_align`, `WfEngine.expr_stk_top`, `WfEngine.init_note_from`
- c_wavefront_base.h, used by capture in opt b1-test: `WfEngine.cur_param_ids`, `WfEngine.cur_param_kr_float_mask`, `WfEngine.cur_param_types`,
  `WfEngine.fn_is_variadic`, `WfLazyProto.tok_len`
- c_wavefront_base.h, used by preamble in cc opt cxx wf b1-test: `WfDeferredInline.emitted`, `WfEngine.decl_is_packed`, `WfEngine.pragma_pack_stk`,
  `WfEngine.pragma_visibility_stk`
- c_wavefront_base.h, used by capture b1 in opt b1-test: `WfEngine.param_ids_ext`, `WfEngine.param_types_ext`
- c_wavefront_base.h, used by unit preamble opt in cc opt cxx wf b1-test: `WfEngine.emitting_deferred`, `WfEngine.keep_fn_count`
- c_wavefront_base.h, used by preamble opt in cc opt cxx wf b1-test: `WfEngine.keep_fn_ids`
- c_wavefront_base.h, used by unit b1 in cc opt cxx wf b1-test: `WfEngine.decl_req_align`
- c_wavefront_base.h, used by unit capture in cc opt cxx wf b1-test: `WfEngine.lazy_saved_locals`
- c_wavefront_base.h, used by unit preamble capture in cc opt cxx wf b1-test: `WfEngine.lazy_protos`
- c_wavefront_base.h, used by unit preamble capture b1 codegen in cc opt cxx wf b1-test: `WfEngine.undo_count`
- c_wavefront_base.h, used by unit preamble capture codegen in cc opt cxx wf b1-test: `WfEngine.decl_is_weak`
- c_wavefront_c17_cold.c, used by b1 in opt b1-test: `WfAsmOp.constr`, `WfAsmOp.expr_e`, `WfAsmOp.expr_s`, `WfAsmOp.is_out`, `WfAsmOp.is_rw`,
  `WfAsmOp.name_id`, `WfEmptyAsmOp.fixed`, `WfEmptyAsmOp.set`, `WfEmptyAsmOp.tie`
- c_wavefront_lower.c, used by b1 in opt b1-test: `WfBuiltinSig.params`, `WfBuiltinSig.result`, `WfDeclItem.decl_ex`, `WfDeclItem.fn_lparen`,
  `WfDeclItem.is_function`, `WfDeclItem.name_id`, `WfDeclItem.ok`, `WfDeclItem.ty`, `WfNamedBuiltinRow.name`, `WfNamedBuiltinRow.sig`
- c_wavefront_lower.c, used by capture b1 in opt b1-test: `WfFnParamRes.dst_pids`, `WfFnParamRes.dst_ptys`, `WfFnParamRes.is_variadic`,
  `WfFnParamRes.nparams`
- c_wavefront_lower.c, used by capture in opt b1-test: `WfFnParamRes.has_special`, `WfFnParamRes.p64_mask`, `WfFnParamRes.record_sig`

### lower: enumerators

- c_wavefront_c17_cold.c, used by b1 in opt b1-test: `WF_SYSV_DOUBLE1`, `WF_SYSV_EMPTY`, `WF_SYSV_INT`, `WF_SYSV_NONE`, `WF_SYSV_SSE`,
  `WF_SYSV_SSE_INT`, `WF_SYSV_VEC16`, `WF_SYSV_X87`
- c_wavefront_c17_cold.c, used by capture b1 in opt b1-test: `WF_SYSV_MEMORY`, `WF_SYSV_WIDE`
- c_wavefront_lower.c, used by b1 in opt b1-test: `WF_BT_BOOL`, `WF_BT_CONSTANT`, `WF_BT_NONE`, `WF_BT_POINTER`, `WF_BT_SAME`, `WF_BT_TYPED`,
  `WF_BT_ULLONG`, `WF_BT_ULONG`, `WF_BUILTIN_ALLOCA`, `WF_BUILTIN_ASSUME`, `WF_BUILTIN_BZHI_DI`, `WF_BUILTIN_BZHI_SI`, `WF_BUILTIN_COMPLEX`,
  `WF_BUILTIN_CONSTANT_P`, `WF_BUILTIN_COUNT`, `WF_BUILTIN_INSERT128I256`, `WF_BUILTIN_KMOVQ`, `WF_BUILTIN_KORTESTZDI`,
  `WF_BUILTIN_LOADDQUQI512_MASK`, `WF_BUILTIN_MEMCPY`, `WF_BUILTIN_MEMMOVE`, `WF_BUILTIN_MEMSET`, `WF_BUILTIN_NONDETERMINISTIC`,
  `WF_BUILTIN_PALIGNR128`, `WF_BUILTIN_PMOVMSKB128`, `WF_BUILTIN_PMOVMSKB256`, `WF_BUILTIN_PMULUDQ128`, `WF_BUILTIN_POPCOUNT`, `WF_BUILTIN_POPCOUNTL`,
  `WF_BUILTIN_POPCOUNTLL`, `WF_BUILTIN_PREFETCH`, `WF_BUILTIN_PSHUFB128`, `WF_BUILTIN_PSHUFD`, `WF_BUILTIN_PSLLQI128`, `WF_BUILTIN_PSRLQI128`,
  `WF_BUILTIN_PTESTZ256`, `WF_BUILTIN_ROTATELEFT32`, `WF_BUILTIN_ROTATELEFT64`, `WF_BUILTIN_ROTATERIGHT32`, `WF_BUILTIN_ROTATERIGHT64`,
  `WF_BUILTIN_SELECTB_512`, `WF_BUILTIN_SHA1MSG1`, `WF_BUILTIN_SHA1MSG2`, `WF_BUILTIN_SHA1NEXTE`, `WF_BUILTIN_SHA1RNDS4`, `WF_BUILTIN_SHA256MSG1`,
  `WF_BUILTIN_SHA256MSG2`, `WF_BUILTIN_SHA256RNDS2`, `WF_BUILTIN_SHUFFLEVECTOR`, `WF_BUILTIN_TRAP`, `WF_BUILTIN_TZCNT_U32`, `WF_BUILTIN_TZCNT_U64`,
  `WF_BUILTIN_UCMPB512_MASK`, `WF_BUILTIN_UNREACHABLE`, `WF_BUILTIN_VPERMI2VARQI512`, `WF_BUILTIN_XGETBV`, `WF_DECL_MODE_FILE`

### lower: macros

- c_wavefront_base.h, used by b1 in opt b1-test: `BUSTER_WF_FUNC_EXTDEF_BIT`, `BUSTER_WF_FUNC_NORETURN_BIT`, `BUSTER_WF_FUNC_STATIC_BIT`,
  `BUSTER_WF_OFFSETOF_INDEXES`, `BUSTER_WF_VAL_LVAL`
- c_wavefront_base.h, used by unit in cc opt cxx wf b1-test: `BUSTER_WF_GINIT_MAX_LEVELS`, `BUSTER_WF_MAX_ENUM_POOL`, `BUSTER_WF_MAX_QFN`,
  `BUSTER_WF_MAX_QFN_PARAMS`, `BUSTER_WF_STACK_ROOM`
- c_wavefront_base.h, used by capture in opt b1-test: `BUSTER_WF_FUNC_LINKAGE_MASK`
- c_wavefront_base.h, used by capture b1 codegen opt in opt b1-test: `BUSTER_WF_FUNC_ALWAYS_INLINE_BIT`
- c_wavefront_c17_cold.c, used by b1 in opt b1-test: `BUSTER_WF_ASM_F32`, `BUSTER_WF_ASM_F64`, `BUSTER_WF_ASM_NO_TIE`, `BUSTER_WF_ASM_SET_IMM`,
  `BUSTER_WF_ASM_SET_MEM`, `BUSTER_WF_TARGET_HAS`
- c_wavefront_lower.c, used by b1 in opt b1-test: `BUSTER_WF_DISCARD_VOLATILE`, `BUSTER_WF_EXPR_OSP_LIMIT`, `BUSTER_WF_INCOMPLETE_ARGUMENT`,
  `BUSTER_WF_INCOMPLETE_OBJECT`, `BUSTER_WF_INCOMPLETE_PARAM`, `BUSTER_WF_INCOMPLETE_RESULT`, `BUSTER_WF_INCOMPLETE_SIZE`,
  `BUSTER_WF_INCOMPLETE_STEP`, `BUSTER_WF_INCOMPLETE_VALUE`, `BUSTER_WF_VEC_CAST_ERROR`
- c_wavefront_token_pairs.c, used by enc in opt: `BUSTER_WF_PAIR_R`

### lower: tables

- c_wavefront_lower.c, used by b1 in opt b1-test: `wf_named_builtins`

## unit

10 functions, 2 inline functions, 63 enumerators, 12 macros.

### unit: functions

- c_wavefront.c, used by preamble in cc opt cxx wf b1-test: `wf_batch_load_source_cold`, `wf_open_source_cold`, `wf_predef_cfg_hash_cold`
- c_wavefront.c, used by preamble entry in cc opt cxx wf b1-test: `wf_compile_memory`, `wf_load_source_buf_into_slab`, `wf_read_source_into_slab`
- c_wavefront.c, used by cli entry in cc opt cxx wf: `wf_write_elf_file`
- c_wavefront.c, used by entry in cc opt cxx: `wf_engine_init_ex`
- c_wavefront.c, used by entry in cc opt: `wf_read_source_fd_into_slab_ex`
- c_wavefront.c, used by preamble cli entry in cc opt cxx wf b1-test: `wf_engine_reset_warm`

### unit: inline functions

- c_wavefront.c, used by preamble in cc opt cxx wf b1-test: `wf_now_ns`
- c_wavefront.c, used by preamble entry in cc opt cxx wf b1-test: `wf_path_is_special_input`

### unit: enumerators

- c_wavefront.c, used by preamble in cc opt cxx wf b1-test: `WF_PRE_K_ARR`, `WF_PRE_K_FIELD`, `WF_PRE_K_SCALARS`, `WF_PRE_K_SET`, `WF_PRE_K_SPARSE`,
  `WF_PRE_K_SRC`, `WF_PRE_K_TABLE`, `WF_PT_ARR_HT_SLOTS`, `WF_PT_ARR_INFO`, `WF_PT_ASM_OFF`, `WF_PT_BINDS`, `WF_PT_DEFINED_BLOOM`, `WF_PT_ENUM_POOL`,
  `WF_PT_F64_KIND`, `WF_PT_F64_LD_HI`, `WF_PT_F64_POOL`, `WF_PT_F64_SRC`, `WF_PT_FN_PROTO`, `WF_PT_FN_SIGS`, `WF_PT_FN_SIG_EXT`, `WF_PT_HDR_CACHE`,
  `WF_PT_I64_IS_LL`, `WF_PT_I64_POOL`, `WF_PT_I64_SRC`, `WF_PT_I64_TYPE`, `WF_PT_INL_DATA`, `WF_PT_INL_DEFS`, `WF_PT_INL_KIND`, `WF_PT_INL_PARAM_IDS`,
  `WF_PT_INL_PARAM_TYPES`, `WF_PT_IS_DEFINED_BITS`, `WF_PT_IS_MACRO_BITS`, `WF_PT_LAZY_PROTOS`, `WF_PT_LAZY_STRUCTS`, `WF_PT_LAZY_TOK_D`,
  `WF_PT_LAZY_TOK_K`, `WF_PT_MACROS`, `WF_PT_MACRO_DEF_HASH`, `WF_PT_MACRO_FLAT_DEP`, `WF_PT_MACRO_IDENT_ID`, `WF_PT_MACRO_PDEP`, `WF_PT_MAC_FAST`,
  `WF_PT_MAC_OF_IDENT`, `WF_PT_MAC_VER`, `WF_PT_PLAN_DEP_BITS`, `WF_PT_PP_BC`, `WF_PT_PP_FLAT_DEPS`, `WF_PT_PP_HS_POOL`, `WF_PT_PP_PARAM_IDS`,
  `WF_PT_PP_PLAN_DEPS`, `WF_PT_PP_TMPLS`, `WF_PT_PP_TOK_DATA`, `WF_PT_PP_TOK_FLAGS`, `WF_PT_PP_TOK_KIND`, `WF_PT_PP_TOK_LEN`, `WF_PT_STRUCTS`,
  `WF_PT_STRUCT_FIELDS`, `WF_PT_SYMS`, `WF_PT_SYM_DIRTY`, `WF_PT_SYM_IDX`, `WF_PT_TAG_DIRTY`, `WF_PT_TAG_STRUCT`, `WF_PT_TY_EXTRA`

### unit: macros

- c_wavefront.c, used by preamble in cc opt cxx wf b1-test: `BUSTER_WF_BU_HAS_SRC`, `BUSTER_WF_BU_QUOTED`, `BUSTER_WF_BU_SCAN_VALID`
- c_wavefront_base.h, used by entry in cc opt: `BUSTER_WF_INIT_BATCH`, `BUSTER_WF_INIT_DENSE_TILE`, `BUSTER_WF_INIT_DIRECT_ELF`,
  `BUSTER_WF_INIT_LARGE_4M`, `BUSTER_WF_INIT_LARGE_SINGLE`, `BUSTER_WF_INIT_MEDIUM_UNIT`, `BUSTER_WF_INIT_SMALL_UNIT`
- c_wavefront_base.h, used by entry in cc opt cxx: `BUSTER_WF_INIT_ALREADY_ZERO`, `BUSTER_WF_INIT_UNITY`

## preamble

4 functions, 2 inline functions, 1 type, 1 field, 1 macro.

### preamble: functions

- c_wavefront.c, used by entry in cc: `wf_batch_compile_unit_cold`, `wf_batch_out_stem`, `wf_batch_preread_cold`
- c_wavefront.c, used by entry in cc opt: `wf_pre_pool_report`

### preamble: inline functions

- c_wavefront.c, used by cli entry in cc opt cxx wf: `wf_compile_unit_pooled`
- c_wavefront_base.h, used by cli entry in cc cxx wf: `wf_pre_pool_active`

### preamble: types

- c_wavefront.c, used by entry in cc: `WfBatchPlan`

### preamble: fields

- c_wavefront.c, used by entry in cc: `WfBatchPlan.order`

### preamble: macros

- c_wavefront_base.h, used by entry in cc: `BUSTER_WF_BATCH_MIN_UNITS`

## trace

11 functions.

### trace: functions

- c_wavefront.c, used by lower in wf: `wf_census_bind_local_cold`, `wf_census_call_args_cold`, `wf_census_func_scan_cold`, `wf_rec_func_begin_cold`,
  `wf_rec_func_end_cold`
- c_wavefront.c, used by engine in wf: `wf_census_note_ind_jmp_cold`, `wf_census_note_switch_table_cold`, `wf_perf_switch_cold`
- c_wavefront.c, used by encode lower in wf: `wf_census_drain_mops_cold`
- c_wavefront.c, used by engine lower in wf: `wf_rec_event_cold`
- c_wavefront.c, used by unit in wf: `wf_rec_unit_finalize_cold`

## ir

52 functions, 46 inline functions, 20 types, 210 fields, 491 enumerators, 49 macros, 9 tables.

### ir: functions

- c_wavefront_opt_ir.c, used by b1 in opt b1-test: `wf_ir_op_is_divrem`, `wf_opt_ir_arena_init_sub_top`, `wf_opt_mod_add_global_reloc`,
  `wf_opt_mod_add_global_unique`, `wf_opt_mod_add_sym`, `wf_opt_mod_add_sym_unique`, `wf_opt_mod_init_ex_opts`, `wf_opt_mod_setup_pools`,
  `wf_opt_ssa_begin_func`, `wf_opt_ssa_bind_mod`, `wf_opt_ssa_decl_local`, `wf_opt_ssa_emit_direct_phi2`, `wf_opt_ssa_emit_in_bb`,
  `wf_opt_ssa_emit_link_cold`, `wf_opt_ssa_emit_stack`, `wf_opt_ssa_emit_stack_off`, `wf_opt_ssa_finalize`, `wf_opt_ssa_mark_bb_addr_taken_cold`,
  `wf_opt_ssa_new_block`, `wf_opt_ssa_read_var`, `wf_opt_ssa_round_up`, `wf_opt_ssa_set_block`, `wf_opt_ssa_write_var`
- c_wavefront_opt_ir.c, used by verify in opt b1-test b2-test: `wf_ir_mask_type`, `wf_ir_may_split_scatter`, `wf_ir_op_is_phi`,
  `wf_opt_analyze_cfg_into`, `wf_opt_term_succ_count`
- c_wavefront_opt_ir.c, used by verify b1 in opt b1-test b2-test: `wf_ir_op_is_terminator`, `wf_ir_type_is_fp`, `wf_ir_type_is_int`
- c_wavefront_opt_ir.c, used by codegen in opt: `wf_opt_ssa_destroy`, `wf_opt_ssa_init_sub_top`
- c_wavefront_opt_ir.c, used by interp in b1-test b2-test: `wf_opt_mod_find_sym`, `wf_opt_mod_sym_name`
- c_wavefront_opt_ir.c, used by verify interp b2_interp b1 in opt b1-test b2-test: `wf_ir_type_bits`, `wf_ir_type_is_vec`
- c_wavefront_opt_ir.c, used by b1 b2 codegen in opt b1-test b2-test enc-test: `wf_opt_ir_arena_init_ex`
- c_wavefront_opt_ir.c, used by b1 codegen in opt b1-test: `wf_opt_mod_destroy`
- c_wavefront_opt_ir.c, used by b2 in b2-test: `wf_opt_crc32c`
- c_wavefront_opt_ir.c, used by mop verify b2 emit in opt b1-test b2-test enc-test: `wf_ir_type_isa`
- c_wavefront_opt_ir.c, used by recognize in b1-test: `wf_opt_homes_to_ssa`
- c_wavefront_opt_ir.c, used by recognize b1 in opt b1-test: `wf_opt_ir_arena_reset`
- c_wavefront_opt_ir.c, used by recognize b1 b2 codegen in opt b1-test b2-test enc-test: `wf_opt_ir_arena_destroy`
- c_wavefront_opt_ir.c, used by recognize b2 in opt b1-test b2-test enc-test: `wf_opt_ir_arena_init`
- c_wavefront_opt_ir.c, used by verify b2_verify b2 in opt b1-test b2-test enc-test: `wf_opt_term_succ_at`
- c_wavefront_opt_ir.c, used by verify interp in opt b1-test b2-test: `wf_ir_scatter_mask`
- c_wavefront_opt_ir.c, used by verify interp b2_interp b2 in opt b1-test b2-test enc-test: `wf_ir_type_is_wide_vec`
- c_wavefront_opt_ir.c, used by verify interp b2_verify b2_interp b2 in opt b1-test b2-test enc-test: `wf_ir_type_is_mask`
- c_wavefront_opt_ir.c, used by verify interp recognize b2_interp b1 in opt b1-test b2-test: `wf_ir_type_bytes`
- c_wavefront_opt_ir.c, used by verify recognize in opt b1-test b2-test: `wf_opt_compute_doms`
- c_wavefront_opt_ir.c, used by verify recognize b2_verify b1 b2 emit codegen in opt b1-test b2-test enc-test: `wf_opt_ir_arena_zalloc`

### ir: inline functions

- c_wavefront_opt_ir.c, used by b1 in opt b1-test: `wf_opt_ssa_emit`, `wf_opt_ssa_emit_fast`, `wf_opt_ssa_ensure_late_stack`,
  `wf_opt_ssa_flush_cur_bb`, `wf_opt_ssa_freeze_clobbered_read`, `wf_opt_ssa_freeze_read`, `wf_opt_ssa_val_ty`, `wf_opt_ssa_var_addr`,
  `wf_opt_ssa_var_declared`, `wf_opt_ssa_var_of`
- c_wavefront_opt_ir.c, used by b2_interp in b1-test b2-test: `wf_ir_vec_is_unary`
- c_wavefront_opt_ir.c, used by b2_verify b2 in opt b1-test b2-test enc-test: `wf_ir_vec_ties`
- c_wavefront_opt_ir.c, used by interp in b1-test b2-test: `wf_ir_vec_index_lane`
- c_wavefront_opt_ir.c, used by mop in opt b1-test b2-test enc-test: `wf_ir_vec_is_mask_logic`
- c_wavefront_opt_ir.c, used by mop b2_interp emit in opt b1-test b2-test enc-test: `wf_ir_vec_is_memory`
- c_wavefront_opt_ir.c, used by verify in opt b1-test b2-test: `wf_ir_vec_op`
- c_wavefront_opt_ir.c, used by verify b1 emit in opt b1-test b2-test: `wf_ir_vec_last_imm`
- c_wavefront_opt_ir.c, used by verify interp in opt b1-test b2-test: `wf_ir_vec_gather_lanes`
- c_wavefront_opt_ir.c, used by verify recognize in opt b1-test b2-test: `wf_opt_dom_dominates`
- c_wavefront_opt_ir.c, used by verify recognize b2_verify b1 b2 enc emit codegen in opt b1-test b2-test enc-test: `wf_opt_ir_arena_alloc`
- c_wavefront_opt_ir.h, used by b1 in opt b1-test: `wf_ir_meta_pack`, `wf_ir_pack_mo`, `wf_ir_vec_pack`
- c_wavefront_opt_ir.h, used by verify in opt b1-test b2-test: `wf_ir_abi_can_be`, `wf_ir_call_agg_count`, `wf_ir_meta_lo`
- c_wavefront_opt_ir.h, used by b2_verify b2_interp b2 emit in opt b1-test b2-test enc-test: `wf_ir_abi_part`, `wf_ir_abi_part_bytes`
- c_wavefront_opt_ir.h, used by verify interp recognize b2_verify b2_interp b1 b2 emit in opt b1-test b2-test enc-test: `wf_ir_aux_hi`, `wf_ir_aux_lo`
- c_wavefront_opt_ir.h, used by b1 b2 in opt b1-test b2-test enc-test: `wf_ir_type_is_narrow`
- c_wavefront_opt_ir.h, used by b2 emit in opt b1-test b2-test enc-test: `wf_ir_abi_takes_regs`
- c_wavefront_opt_ir.h, used by b2_interp b1 emit in opt b1-test b2-test: `wf_ir_aux_pack`
- c_wavefront_opt_ir.h, used by b2_interp b2 in opt b1-test b2-test enc-test: `wf_ir_abi_reg_bytes`
- c_wavefront_opt_ir.h, used by b2_verify b2 in opt b1-test b2-test enc-test: `wf_ir_store_exchanges`
- c_wavefront_opt_ir.h, used by b2_verify b2 emit in opt b1-test b2-test enc-test: `wf_ir_abi_copy_bytes`
- c_wavefront_opt_ir.h, used by b2_verify b2_interp b1 b2 emit in opt b1-test b2-test enc-test: `wf_ir_abi_align`
- c_wavefront_opt_ir.h, used by interp b2_interp in b1-test b2-test: `wf_ir_meta_hi`
- c_wavefront_opt_ir.h, used by recognize in b1-test: `wf_ir_get_fp_contract`
- c_wavefront_opt_ir.h, used by verify b1 in opt b1-test b2-test: `wf_ir_fconst_is_pooled`
- c_wavefront_opt_ir.h, used by verify b2_verify b2_interp b1 b2 in opt b1-test b2-test enc-test: `wf_ir_abi_in_memory`
- c_wavefront_opt_ir.h, used by verify b2_verify b2_interp b1 b2 emit in opt b1-test b2-test enc-test: `wf_ir_abi_base`
- c_wavefront_opt_ir.h, used by verify interp b1 in opt b1-test b2-test: `wf_ir_fconst_pieces`
- c_wavefront_opt_ir.h, used by verify interp b2_interp b1 in opt b1-test b2-test: `wf_ir_get_mo`
- c_wavefront_opt_ir.h, used by verify interp b2_verify b2_interp b2 emit in opt b1-test b2-test enc-test: `wf_ir_vec_what`
- c_wavefront_opt_ir.h, used by verify interp emit in opt b1-test b2-test: `wf_ir_vec_imm`

### ir: types

- c_wavefront_opt_ir.c, used by verify in opt b1-test b2-test: `WfOptCfgAnalysis`
- c_wavefront_opt_ir.c, used by verify recognize in opt b1-test b2-test: `WfOptDomTree`
- c_wavefront_opt_ir.h, used by b1 in opt b1-test: `WfOptGlobalReloc`, `WfOptIndTarget`, `WfOptInst`, `WfOptInstAux`, `WfOptSwitchCase`
- c_wavefront_opt_ir.h, used by interp in b1-test b2-test: `WfOptIrOp`, `WfOptTraceEvent`, `WfOptVec`
- c_wavefront_opt_ir.h, used by codegen in opt: `WfOptModule`, `WfOptSsaBuilder`
- c_wavefront_opt_ir.h, used by b2 in b2-test: `WfOptSymbol`
- c_wavefront_opt_ir.h, used by b2_verify b2_interp b1 b2 emit in opt b1-test b2-test enc-test: `WfOptConst128`
- c_wavefront_opt_ir.h, used by emit in opt b2-test: `WfOptX86`
- c_wavefront_opt_ir.h, used by recognize in b1-test: `WfOptFunc`
- c_wavefront_opt_ir.h, used by recognize b1 b2 codegen in opt b1-test b2-test enc-test: `WfOptIrArena`
- c_wavefront_opt_ir.h, used by verify codegen in opt b1-test b2-test: `WfOptVerifyResult`
- c_wavefront_opt_ir.h, used by verify interp in opt b1-test b2-test: `WfOptVecShape`
- c_wavefront_opt_ir.h, used by verify interp b2_verify b1 b2 in opt b1-test b2-test enc-test: `WfOptHomeWrite`

### ir: fields

- c_wavefront_opt_ir.c, used by verify in opt b1-test b2-test: `WfOptCfgAnalysis.call_site_count`, `WfOptCfgAnalysis.cycle_scc_count`,
  `WfOptDomTree.tin`
- c_wavefront_opt_ir.c, used by recognize in b1-test: `WfOptDomTree.rpo_num`
- c_wavefront_opt_ir.h, used by b1 in opt b1-test: `WfOptIrArena.dirty_top`, `WfOptIrArena.generation`, `WfOptIrArena.raw_base`,
  `WfOptModule.arena_orig_cap`, `WfOptModule.aux_buf`, `WfOptModule.data_cap`, `WfOptModule.func_cap`, `WfOptModule.insts_buf`,
  `WfOptModule.insts_cap`, `WfOptModule.insts_used`, `WfOptModule.isa`, `WfOptModule.param_cap`, `WfOptModule.reloc_cap`, `WfOptModule.reloc_count`,
  `WfOptModule.str_cap`, `WfOptSsaBuilder.any_ssa_read_escaped`, `WfOptSsaBuilder.bb0_param_count`, `WfOptSsaBuilder.bb_count`,
  `WfOptSsaBuilder.bb_tail`, `WfOptSsaBuilder.bb_write_head`, `WfOptSsaBuilder.block_count`, `WfOptSsaBuilder.call_arg_cap`,
  `WfOptSsaBuilder.call_arg_count`, `WfOptSsaBuilder.call_args`, `WfOptSsaBuilder.call_site_count`, `WfOptSsaBuilder.const_pool`,
  `WfOptSsaBuilder.const_pool_cap`, `WfOptSsaBuilder.const_pool_count`, `WfOptSsaBuilder.cur_bb`, `WfOptSsaBuilder.cur_bb_contig`,
  `WfOptSsaBuilder.cur_bb_epoch`, `WfOptSsaBuilder.dedup_default`, `WfOptSsaBuilder.dedup_reads`, `WfOptSsaBuilder.draft_aux`,
  `WfOptSsaBuilder.draft_cap`, `WfOptSsaBuilder.draft_count`, `WfOptSsaBuilder.draft_inst`, `WfOptSsaBuilder.emit_order_cnt`,
  `WfOptSsaBuilder.fallback_scratch`, `WfOptSsaBuilder.first_ssa_read_inst`, `WfOptSsaBuilder.has_expr_bb_switch`, `WfOptSsaBuilder.has_goto`,
  `WfOptSsaBuilder.ind_target_cap`, `WfOptSsaBuilder.ind_target_count`, `WfOptSsaBuilder.ind_targets`, `WfOptSsaBuilder.late_alloca_id`,
  `WfOptSsaBuilder.late_objects`, `WfOptSsaBuilder.slab_end_used`, `WfOptSsaBuilder.ssa_read_bb`, `WfOptSsaBuilder.ssa_read_cap`,
  `WfOptSsaBuilder.ssa_read_count`, `WfOptSsaBuilder.ssa_read_escaped`, `WfOptSsaBuilder.ssa_read_ty`, `WfOptSsaBuilder.ssa_read_var`,
  `WfOptSsaBuilder.switch_case_cap`, `WfOptSsaBuilder.switch_case_count`, `WfOptSsaBuilder.switch_cases`, `WfOptSsaBuilder.var_cap`,
  `WfOptSsaBuilder.var_count`, `WfOptSsaBuilder.vars`, `WfOptSsaBuilder.write_cap`, `WfOptSsaBuilder.write_count`, `WfOptSsaBuilder.writes`,
  `WfOptSsaVar.alloca_inst`, `WfOptSsaVar.alloca_off`, `WfOptSsaVar.cur_bb_gen`, `WfOptSsaVar.cur_bb_val`, `WfOptSsaVar.def_count`,
  `WfOptSsaVar.ir_ty`, `WfOptSsaVar.is_stack_homed`, `WfOptSsaVar.last_def_bb`, `WfOptSsaVar.last_def_val`, `WfOptSsaVar.last_write_epoch`,
  `WfOptSsaVar.last_write_ev`, `WfOptSsaVar.read_flags`, `WfOptSsaVar.shared_ridx`, `WfOptSsaWriteRec.bb`, `WfOptSsaWriteRec.next_in_bb`,
  `WfOptSsaWriteRec.val_inst`, `WfOptSsaWriteRec.var_id`
- c_wavefront_opt_ir.h, used by interp in b1-test b2-test: `WfOptInterpResult.err`, `WfOptInterpResult.exit_code`, `WfOptInterpResult.ret_f64`,
  `WfOptInterpResult.ret_hi64`, `WfOptInterpResult.ret_u64`, `WfOptInterpResult.ret_vec`, `WfOptInterpResult.stderr_buf`,
  `WfOptInterpResult.stderr_len`, `WfOptInterpResult.stdout_buf`, `WfOptInterpResult.stdout_len`, `WfOptInterpResult.trace`,
  `WfOptInterpResult.trace_count`, `WfOptModule.data_used`, `WfOptTraceEvent.addr`, `WfOptTraceEvent.kind`, `WfOptTraceEvent.mem_order`,
  `WfOptTraceEvent.size_or_subop`, `WfOptTraceEvent.sym_id`, `WfOptTraceEvent.val0`, `WfOptTraceEvent.val1`
- c_wavefront_opt_ir.h, used by verify interp recognize b2_verify b2_interp b1 b2 emit in opt b1-test b2-test enc-test: `WfOptBlock.inst_off`,
  `WfOptFunc.aux`, `WfOptFunc.blocks`, `WfOptFunc.call_args`, `WfOptFunc.home_count`, `WfOptFunc.insts`, `WfOptInst.op`, `WfOptInst.op0`,
  `WfOptInst.ty`, `WfOptInstAux.imm_u64`
- c_wavefront_opt_ir.h, used by b1 codegen in opt b1-test: `WfOptIrArena.base`, `WfOptIrArena.cap`, `WfOptIrArena.high_water`, `WfOptIrArena.owned`,
  `WfOptModule.arena`, `WfOptModule.sym_cap`, `WfOptSsaBuilder.scratch`, `WfOptSymbol.align`
- c_wavefront_opt_ir.h, used by interp b1 codegen in opt b1-test b2-test: `WfOptGlobalReloc.addend`, `WfOptGlobalReloc.byte_off`,
  `WfOptGlobalReloc.target_sym`, `WfOptModule.relocs`, `WfOptSymbol.data_off`, `WfOptSymbol.data_size`, `WfOptSymbol.reloc_count`,
  `WfOptSymbol.reloc_off`
- c_wavefront_opt_ir.h, used by verify in opt b1-test b2-test: `WfOptFunc.ind_target_count`, `WfOptFunc.pred_count`, `WfOptVerifyResult.bb_idx`,
  `WfOptVerifyResult.err`, `WfOptVerifyResult.func_idx`
- c_wavefront_opt_ir.h, used by verify interp b1 in opt b1-test b2-test: `WfOptIndTarget.target_bb`, `WfOptModule.param_agg_sizes`,
  `WfOptSymbol.param_count`, `WfOptSymbol.param_off`, `WfOptSymbol.ret_ty`
- c_wavefront_opt_ir.h, used by verify interp b2_verify b1 b2 in opt b1-test b2-test enc-test: `WfOptBlock.hw_count`, `WfOptBlock.hw_off`,
  `WfOptFunc.home_writes`, `WfOptHomeWrite.home`, `WfOptHomeWrite.val`
- c_wavefront_opt_ir.h, used by verify interp b2_verify b2_interp b1 b2 emit in opt b1-test b2-test enc-test: `WfOptConst128.hi`, `WfOptConst128.lo`,
  `WfOptFunc.const_pool`, `WfOptFunc.home_tys`, `WfOptInstAux.meta`
- c_wavefront_opt_ir.h, used by interp b2_interp in b1-test b2-test: `WfOptInterpResult.exited`, `WfOptInterpResult.msg`, `WfOptInterpResult.ok`,
  `WfOptInterpResult.steps`
- c_wavefront_opt_ir.h, used by verify codegen in opt b1-test b2-test: `WfOptVerifyResult.inst_idx`, `WfOptVerifyResult.msg`, `WfOptVerifyResult.ok`
- c_wavefront_opt_ir.h, used by verify interp b2_interp b1 emit in opt b1-test b2-test: `WfOptFunc.param_count`, `WfOptFunc.param_off`,
  `WfOptModule.param_tys`
- c_wavefront_opt_ir.h, used by verify recognize b2_verify b1 b2 emit in opt b1-test b2-test enc-test: `WfOptBlock.pred_count`, `WfOptBlock.pred_off`,
  `WfOptFunc.preds`
- c_wavefront_opt_ir.h, used by verify recognize b2_verify b2_interp b1 b2 emit in opt b1-test b2-test enc-test: `WfOptBlock.inst_count`,
  `WfOptBlock.succ_count`, `WfOptBlock.succ_off`
- c_wavefront_opt_ir.h, used by interp b1 in opt b1-test b2-test: `WfOptIndTarget.edge_ord`, `WfOptSwitchCase.edge_ord`
- c_wavefront_opt_ir.h, used by interp b2_interp b1 emit in opt b1-test b2-test: `WfOptFunc.switch_cases`, `WfOptSwitchCase.value`
- c_wavefront_opt_ir.h, used by recognize b2_interp codegen in opt b1-test b2-test: `WfOptSymbol.name_len`, `WfOptSymbol.name_off`
- c_wavefront_opt_ir.h, used by verify b2_verify b1 b2 in opt b1-test b2-test enc-test: `WfOptFunc.home_write_count`, `WfOptFunc.ret_agg_size`
- c_wavefront_opt_ir.h, used by verify interp b2_interp in opt b1-test b2-test: `WfOptModule.param_used`, `WfOptSymbol.func_idx`
- c_wavefront_opt_ir.h, used by verify interp b2_interp b1 in opt b1-test b2-test: `WfOptFunc.ret_ty`, `WfOptSymbol.is_variadic`
- c_wavefront_opt_ir.h, used by verify interp recognize b2_interp b1 b2 codegen in opt b1-test b2-test enc-test: `WfOptModule.func_count`,
  `WfOptModule.funcs`
- c_wavefront_opt_ir.h, used by verify interp recognize b2_verify b1 b2 in opt b1-test b2-test enc-test: `WfOptInst.op1`, `WfOptInstAux.alias_id`
- c_wavefront_opt_ir.h, used by verify interp recognize b2_verify b2 in opt b1-test b2-test enc-test: `WfOptBlock.phi_count`, `WfOptFunc.phi_args`
- c_wavefront_opt_ir.h, used by verify interp recognize b2_verify b2_interp b1 b2 in opt b1-test b2-test enc-test: `WfOptInst.flags`, `WfOptInst.op2`
- c_wavefront_opt_ir.h, used by b2 in opt b1-test b2-test enc-test: `WfOptBlock.dom_parent`
- c_wavefront_opt_ir.h, used by b2 in b2-test: `WfOptModule.str_used`
- c_wavefront_opt_ir.h, used by emit in opt b2-test: `WfOptFunc.switch_case_count`
- c_wavefront_opt_ir.h, used by interp b2_interp b1 in opt b1-test b2-test: `WfOptSwitchCase.target_bb`
- c_wavefront_opt_ir.h, used by interp codegen in opt b1-test b2-test: `WfOptModule.data_pool`
- c_wavefront_opt_ir.h, used by recognize b2_interp b1 b2 in opt b1-test b2-test: `WfOptFunc.sym_id`
- c_wavefront_opt_ir.h, used by recognize b2_interp b2 codegen in opt b1-test b2-test: `WfOptModule.str_pool`
- c_wavefront_opt_ir.h, used by verify b2 in opt b1-test b2-test enc-test: `WfOptBlock.flags`
- c_wavefront_opt_ir.h, used by verify b2 emit in opt b1-test b2-test enc-test: `WfOptFunc.succ_count`
- c_wavefront_opt_ir.h, used by verify b2_verify b2 emit in opt b1-test b2-test enc-test: `WfOptFunc.isa`
- c_wavefront_opt_ir.h, used by verify b2_verify b2_interp emit in opt b1-test b2-test: `WfOptFunc.const_pool_count`
- c_wavefront_opt_ir.h, used by verify interp in opt b1-test b2-test: `WfOptFunc.ind_targets`
- c_wavefront_opt_ir.h, used by verify interp b1 b2 emit codegen in opt b1-test b2-test enc-test: `WfOptSymbol.flags`
- c_wavefront_opt_ir.h, used by verify interp b2_interp b1 emit codegen in opt b1-test b2-test: `WfOptSymbol.kind`
- c_wavefront_opt_ir.h, used by verify interp recognize b2 in opt b1-test b2-test enc-test: `WfOptFunc.phi_arg_count`
- c_wavefront_opt_ir.h, used by verify interp recognize b2_interp b1 b2 emit in opt b1-test b2-test: `WfOptModule.sym_count`
- c_wavefront_opt_ir.h, used by verify interp recognize b2_interp b1 b2 emit codegen in opt b1-test b2-test: `WfOptModule.syms`
- c_wavefront_opt_ir.h, used by verify interp recognize b2_interp b2 emit in opt b1-test b2-test enc-test: `WfOptFunc.flags`
- c_wavefront_opt_ir.h, used by verify interp recognize b2_verify b1 b2 emit in opt b1-test b2-test enc-test: `WfOptFunc.block_count`
- c_wavefront_opt_ir.h, used by verify interp recognize b2_verify b2_interp b1 b2 emit codegen in opt b1-test b2-test enc-test: `WfOptFunc.inst_count`
- c_wavefront_opt_ir.h, used by verify recognize in opt b1-test b2-test: `WfOptFunc.loop_count`
- c_wavefront_opt_ir.h, used by verify recognize b2 in opt b1-test b2-test enc-test: `WfOptFunc.call_arg_count`
- c_wavefront_opt_ir.h, used by verify recognize b2_interp b1 b2 emit in opt b1-test b2-test enc-test: `WfOptFunc.succs`
- c_wavefront_opt_ir.h, used by verify recognize b2_verify b1 b2 codegen in opt b1-test b2-test enc-test: `WfOptIrArena.used`

### ir: enumerators

- c_wavefront_opt_ir.h, used by verify in opt b1-test b2-test: `WF_IR_MO_COUNT`, `WF_IR_OT_AGG`, `WF_IR_OT_ATOMIC_VALUE`, `WF_IR_OT_FP`,
  `WF_IR_OT_FP_NARROWER_RESULT`, `WF_IR_OT_FP_WIDER_RESULT`, `WF_IR_OT_I1`, `WF_IR_OT_I128`, `WF_IR_OT_I64`, `WF_IR_OT_INT`,
  `WF_IR_OT_INT_NARROWER_RESULT`, `WF_IR_OT_INT_OR_PTR`, `WF_IR_OT_INT_WIDER_RESULT`, `WF_IR_OT_MASK`, `WF_IR_OT_MASK_OR_I64`, `WF_IR_OT_NONE`,
  `WF_IR_OT_NONZERO_BYTES`, `WF_IR_OT_PTR`, `WF_IR_OT_SAME_BITS_RESULT`, `WF_IR_OT_SAME_OP0`, `WF_IR_OT_SAME_RESULT`, `WF_IR_OT_STORED_VALUE`,
  `WF_IR_OT_VEC`, `WF_IR_RT_AGG`, `WF_IR_RT_ATOMIC`, `WF_IR_RT_BITS`, `WF_IR_RT_FCONST`, `WF_IR_RT_FP`, `WF_IR_RT_I1`, `WF_IR_RT_I128`,
  `WF_IR_RT_I64`, `WF_IR_RT_ICONST`, `WF_IR_RT_INT`, `WF_IR_RT_LOAD`, `WF_IR_RT_MASK`, `WF_IR_RT_NONE`, `WF_IR_RT_NONVOID`, `WF_IR_RT_PTR`,
  `WF_IR_RT_VEC`, `WF_IR_RT_VOID`, `WF_IR_TR_ATOMIC`, `WF_IR_TR_ATOMIC_WEAK`, `WF_IR_TR_DIVREM`, `WF_IR_TR_EXACT`, `WF_IR_TR_FP_FLAGS`,
  `WF_IR_TR_INT_WRAP`, `WF_IR_TR_VOLATILE`, `WF_VERIFY_ERR_ATOMIC_ORDER`, `WF_VERIFY_ERR_BLOCK_RANGE`, `WF_VERIFY_ERR_CALL_SIGNATURE`,
  `WF_VERIFY_ERR_CFG_EDGE`, `WF_VERIFY_ERR_DOMINANCE`, `WF_VERIFY_ERR_EDGE_ORDINAL`, `WF_VERIFY_ERR_EMPTY_FUNC`, `WF_VERIFY_ERR_ENTRY_HAS_PREDS`,
  `WF_VERIFY_ERR_FAKE_ACYCLIC`, `WF_VERIFY_ERR_FAKE_LEAF`, `WF_VERIFY_ERR_FEATURES`, `WF_VERIFY_ERR_FLAGS`, `WF_VERIFY_ERR_INVALID_OP`,
  `WF_VERIFY_ERR_LOOP_COUNT`, `WF_VERIFY_ERR_OOM`, `WF_VERIFY_ERR_OPERAND_RANGE`, `WF_VERIFY_ERR_PARAM_PLACEMENT`, `WF_VERIFY_ERR_PHI_ARITY`,
  `WF_VERIFY_ERR_PHI_DOMINANCE`, `WF_VERIFY_ERR_PHI_PLACEMENT`, `WF_VERIFY_ERR_SCATTER_PAIR`, `WF_VERIFY_ERR_SYMBOL`, `WF_VERIFY_ERR_TERMINATOR`,
  `WF_VERIFY_ERR_TYPE_MISMATCH`, `WF_X86_LAST_ASM`, `WF_X86_LAST_NUL`, `WF_X86_LAST_SYS`
- c_wavefront_opt_ir.h, used by mop in opt b1-test b2-test enc-test: `WF_VEC_BLENDB`, `WF_VEC_BLENDD`, `WF_VEC_BLENDQ`, `WF_VEC_BLENDW`,
  `WF_VEC_CMPI16`, `WF_VEC_CMPI32`, `WF_VEC_CMPI8`, `WF_VEC_CMPU16`, `WF_VEC_CMPU32`, `WF_VEC_CMPU64`, `WF_VEC_CMPU8`, `WF_VEC_COMPRESSB`,
  `WF_VEC_COMPRESSD`, `WF_VEC_COMPRESSW`, `WF_VEC_EXPANDB`, `WF_VEC_EXPANDD`, `WF_VEC_EXPANDQ`, `WF_VEC_EXPANDW`, `WF_VEC_GATHERDD`,
  `WF_VEC_GATHERDQ`, `WF_VEC_GATHERQD`, `WF_VEC_GATHERQQ`, `WF_VEC_KFROM`, `WF_VEC_KJOIN`, `WF_VEC_KNOT`, `WF_VEC_KSHR`, `WF_VEC_KSIZE`, `WF_VEC_KTO`,
  `WF_VEC_KXOR`, `WF_VEC_LANESB`, `WF_VEC_LANESD`, `WF_VEC_LANESQ`, `WF_VEC_LANESW`, `WF_VEC_LOADB`, `WF_VEC_LOADD`, `WF_VEC_LOADQ`, `WF_VEC_LOADW`,
  `WF_VEC_SCATTERDD`, `WF_VEC_SCATTERDQ`, `WF_VEC_SCATTERQD`, `WF_VEC_SCATTERQQ`, `WF_VEC_SPLATB`, `WF_VEC_SPLATD`, `WF_VEC_SPLATQ`, `WF_VEC_SPLATW`,
  `WF_VEC_STOREB`, `WF_VEC_STORED`, `WF_VEC_STOREQ`, `WF_VEC_STOREW`
- c_wavefront_opt_ir.h, used by mop interp b1 in opt b1-test b2-test enc-test: `WF_VEC_ADDPD`, `WF_VEC_ADDPS`, `WF_VEC_CMPPD`, `WF_VEC_CMPPS`,
  `WF_VEC_DIVPD`, `WF_VEC_DIVPS`, `WF_VEC_MULPD`, `WF_VEC_MULPS`, `WF_VEC_PADDB`, `WF_VEC_PADDQ`, `WF_VEC_PALIGNR`, `WF_VEC_PAND`, `WF_VEC_PCMPEQB`,
  `WF_VEC_PCMPEQD`, `WF_VEC_PCMPGTB`, `WF_VEC_PCMPGTD`, `WF_VEC_PMULLW`, `WF_VEC_PMULUDQ`, `WF_VEC_POR`, `WF_VEC_PSLLQ`, `WF_VEC_PSLLW`,
  `WF_VEC_PSRAD`, `WF_VEC_PSRAW`, `WF_VEC_PSRLD`, `WF_VEC_PSRLQ`, `WF_VEC_PSRLW`, `WF_VEC_PSUBB`, `WF_VEC_PSUBQ`, `WF_VEC_PUNPCKHBW`,
  `WF_VEC_PUNPCKHDQ`, `WF_VEC_PUNPCKHQDQ`, `WF_VEC_PUNPCKHWD`, `WF_VEC_PUNPCKLBW`, `WF_VEC_PUNPCKLDQ`, `WF_VEC_PUNPCKLQDQ`, `WF_VEC_PUNPCKLWD`,
  `WF_VEC_PXOR`, `WF_VEC_SHA1MSG1`, `WF_VEC_SHA1MSG2`, `WF_VEC_SHA1NEXTE`, `WF_VEC_SHA1RNDS4`, `WF_VEC_SHA256MSG1`, `WF_VEC_SHUFPS`, `WF_VEC_SUBPD`,
  `WF_VEC_SUBPS`
- c_wavefront_opt_ir.h, used by mop interp in opt b1-test b2-test enc-test: `WF_VEC_CMPF32`, `WF_VEC_CMPF64`, `WF_VEC_CMPI64`, `WF_VEC_COMPRESSQ`,
  `WF_VEC_KAND`, `WF_VEC_KANDN`, `WF_VEC_KOR`, `WF_VEC_KSHL`, `WF_VEC_PADDD`, `WF_VEC_PADDW`, `WF_VEC_PCMPEQW`, `WF_VEC_PCMPGTW`, `WF_VEC_PMULLD`,
  `WF_VEC_PMULLQ`, `WF_VEC_PSLLD`, `WF_VEC_PSLLDI`, `WF_VEC_PSLLQI`, `WF_VEC_PSLLWI`, `WF_VEC_PSRADI`, `WF_VEC_PSRAQI`, `WF_VEC_PSRAWI`,
  `WF_VEC_PSRLDI`, `WF_VEC_PSRLQI`, `WF_VEC_PSRLWI`, `WF_VEC_PSUBD`, `WF_VEC_PSUBW`
- c_wavefront_opt_ir.h, used by interp in b1-test b2-test: `WF_INTERP_ERR_BAD_BLOCKADDR`, `WF_INTERP_ERR_BAD_FILE`, `WF_INTERP_ERR_CALL_DEPTH`,
  `WF_INTERP_ERR_CALL_SIGNATURE`, `WF_INTERP_ERR_DIV_ZERO`, `WF_INTERP_ERR_EXACT_LOSS`, `WF_INTERP_ERR_GUARD_PAGE`, `WF_INTERP_ERR_INVALID_IR`,
  `WF_INTERP_ERR_NSW_OVERFLOW`, `WF_INTERP_ERR_NULL_DEREF`, `WF_INTERP_ERR_NUW_OVERFLOW`, `WF_INTERP_ERR_OOB`, `WF_INTERP_ERR_RO_WRITE`,
  `WF_INTERP_ERR_SHIFT_COUNT`, `WF_INTERP_ERR_SIGNED_OVERFLOW`, `WF_INTERP_ERR_UAF`, `WF_INTERP_ERR_UNALIGNED`, `WF_INTERP_ERR_UNALLOWED_EXTERN`,
  `WF_INTERP_ERR_UNDEF_USE`, `WF_TRACE_EXTERN_CALL`, `WF_TRACE_SYSCALL`
- c_wavefront_opt_ir.h, used by verify interp in opt b1-test b2-test: `WF_VEC_SHAPE_BITS`, `WF_VEC_SHAPE_FROM`, `WF_VEC_SHAPE_HALF`,
  `WF_VEC_SHAPE_KBITS`, `WF_VEC_SHAPE_KFROM`, `WF_VEC_SHAPE_KJOIN`, `WF_VEC_SHAPE_KLANES`, `WF_VEC_SHAPE_KNOT`, `WF_VEC_SHAPE_KSHIFT`,
  `WF_VEC_SHAPE_KSIZE`, `WF_VEC_SHAPE_KTO`, `WF_VEC_SHAPE_LANES`, `WF_VEC_SHAPE_MASK`, `WF_VEC_SHAPE_PICK`, `WF_VEC_SHAPE_SHIFT`,
  `WF_VEC_SHAPE_SHIFT_BY`, `WF_VEC_SHAPE_SHUFFLE`, `WF_VEC_SHAPE_SPLAT`, `WF_VEC_SHAPE_TABLE`, `WF_VEC_SHAPE_TO`, `WF_VEC_SHAPE_WHOLE`
- c_wavefront_opt_ir.h, used by verify interp recognize b2_verify b1 b2 in opt b1-test b2-test enc-test: `WF_IR_OP_AGG_LOAD`, `WF_IR_OP_AGG_STORE`,
  `WF_IR_OP_ATOMIC_LOAD`, `WF_IR_OP_ATOMIC_RMW`, `WF_IR_OP_BLOCKADDR`, `WF_IR_OP_FCONST`, `WF_IR_OP_ICONST`, `WF_IR_OP_INLINE_ASM`, `WF_IR_OP_LOAD`,
  `WF_IR_OP_MEMCPY`, `WF_IR_OP_PHI`, `WF_IR_OP_PHI2`, `WF_IR_OP_RET`, `WF_IR_OP_SELECT`, `WF_IR_OP_STORE`, `WF_IR_OP_SYMADDR`, `WF_IR_OP_SYSCALL`,
  `WF_IR_OP_UNDEF`, `WF_IR_OP_VA_ARG`, `WF_IR_OP_X86_NUL`, `WF_IR_OP_X86_SYS`
- c_wavefront_opt_ir.h, used by verify interp recognize b2_verify b2_interp b1 b2 emit in opt b1-test b2-test enc-test: `WF_IR_OP_ADD`,
  `WF_IR_OP_ALLOCA`, `WF_IR_OP_ASHR`, `WF_IR_OP_BITCAST`, `WF_IR_OP_FCMP`, `WF_IR_OP_FPTOSI`, `WF_IR_OP_FPTOUI`, `WF_IR_OP_ICMP`, `WF_IR_OP_LSHR`,
  `WF_IR_OP_MUL`, `WF_IR_OP_NEG`, `WF_IR_OP_NOT`, `WF_IR_OP_PARAM`, `WF_IR_OP_PTRTOINT`, `WF_IR_OP_SEXT`, `WF_IR_OP_SHL`, `WF_IR_OP_SITOFP`,
  `WF_IR_OP_SUB`, `WF_IR_OP_TRUNC`, `WF_IR_OP_UITOFP`
- c_wavefront_opt_ir.h, used by interp recognize b2_verify b2_interp b1 b2 emit in opt b1-test b2-test enc-test: `WF_IR_ICMP_EQ`, `WF_IR_ICMP_NE`,
  `WF_IR_OP_AND`, `WF_IR_OP_FADD`, `WF_IR_OP_FDIV`, `WF_IR_OP_FMUL`, `WF_IR_OP_FNEG`, `WF_IR_OP_FPEXT`, `WF_IR_OP_FPTRUNC`, `WF_IR_OP_FSUB`,
  `WF_IR_OP_OR`, `WF_IR_OP_SDIV`, `WF_IR_OP_UREM`, `WF_IR_OP_XOR`, `WF_IR_OP_ZEXT`
- c_wavefront_opt_ir.h, used by interp b2_interp in b1-test b2-test: `WF_INTERP_ERR_ABORT`, `WF_INTERP_ERR_BAD_FN_PTR`, `WF_INTERP_ERR_BAD_VA`,
  `WF_INTERP_ERR_NO_ENTRY`, `WF_INTERP_ERR_OOM`, `WF_INTERP_ERR_STEP_LIMIT`, `WF_INTERP_ERR_UNREACHABLE`, `WF_TRACE_ATOMIC_CAS`,
  `WF_TRACE_ATOMIC_LOAD`, `WF_TRACE_ATOMIC_RMW`, `WF_TRACE_ATOMIC_STORE`, `WF_TRACE_FENCE`, `WF_TRACE_VOLATILE_LOAD`, `WF_TRACE_VOLATILE_STORE`
- c_wavefront_opt_ir.h, used by interp recognize b2_verify b1 b2 in opt b1-test b2-test enc-test: `WF_IR_OP_ATOMIC_CAS`, `WF_IR_OP_BR`,
  `WF_IR_OP_COND_BR`, `WF_IR_OP_FENCE`, `WF_IR_OP_I128_HI`, `WF_IR_OP_I128_LO`, `WF_IR_OP_I128_MAKE`, `WF_IR_OP_MEMSET`, `WF_IR_OP_NOP`,
  `WF_IR_OP_PTRADD`, `WF_IR_OP_UNREACHABLE`, `WF_IR_OP_VA_COPY`, `WF_IR_OP_VA_END`, `WF_IR_OP_VA_START`
- c_wavefront_opt_ir.h, used by b2 in opt b1-test b2-test enc-test: `WF_IR_TR_B2_ALLOCA`, `WF_IR_TR_B2_ROOT`, `WF_IR_TR_B2_SPECIAL_USES`,
  `WF_IR_TR_B2_USE0_EXTRA`, `WF_IR_TR_B2_VROOT`, `WF_IR_TR_BARRIER`, `WF_IR_TR_PHI`, `WF_IR_TR_READS_MEMORY`, `WF_IR_TR_REMAT_ALLOCA`,
  `WF_IR_TR_REMAT_ALWAYS`, `WF_IR_TR_SPECIAL`, `WF_IR_TR_WRITES_MEMORY`
- c_wavefront_opt_ir.h, used by interp b1 emit in opt b1-test b2-test: `WF_X86_BSF`, `WF_X86_BSR`, `WF_X86_BSWAP`, `WF_X86_BZHI`, `WF_X86_CVTSD2SI`,
  `WF_X86_FS0`, `WF_X86_LZCNT`, `WF_X86_POPCNT`, `WF_X86_SHA256RNDS2`, `WF_X86_TZCNT`, `WF_X86_VMOVDQU8`, `WF_X86_VPERMI2B`
- c_wavefront_opt_ir.h, used by interp b2_verify b2 in opt b1-test b2-test enc-test: `WF_IR_FCMP_ONE`, `WF_IR_FCMP_ORD`, `WF_IR_FCMP_UEQ`,
  `WF_IR_FCMP_UGE`, `WF_IR_FCMP_UGT`, `WF_IR_FCMP_ULE`, `WF_IR_FCMP_ULT`, `WF_IR_FCMP_UNO`, `WF_X86_LAST_FIXED`
- c_wavefront_opt_ir.h, used by verify interp recognize b2_verify b2 in opt b1-test b2-test enc-test: `WF_IR_OP_LOAD_ALIGNED_PAGE`,
  `WF_IR_OP_VEC_GATHER`, `WF_IR_OP_VEC_LOAD`, `WF_IR_OP_VEC_MASK`, `WF_IR_OP_VEC_SCATTER`, `WF_IR_OP_VEC_STORE`, `WF_IR_OP_VEXTRACT_LANE`,
  `WF_IR_OP_VINSERT_LANE`
- c_wavefront_opt_ir.h, used by b1 in opt b1-test: `WF_IR_ABI_MEMORY`, `WF_IR_ABI_MEMORY16`, `WF_IR_ABI_MEMORY32`, `WF_IR_ABI_MEMORY64`,
  `WF_IR_ABI_SSE_INT`, `WF_IR_MO_RELAXED`, `WF_IR_MO_SEQ_CST`
- c_wavefront_opt_ir.h, used by interp b2_verify b1 b2 in opt b1-test b2-test enc-test: `WF_IR_FCMP_OEQ`, `WF_IR_FCMP_OGE`, `WF_IR_FCMP_OGT`,
  `WF_IR_FCMP_OLE`, `WF_IR_FCMP_OLT`, `WF_IR_FCMP_UNE`, `WF_IR_ICMP_UGE`
- c_wavefront_opt_ir.h, used by b1 emit in opt b1-test b2-test: `WF_X86_CMPXCHG16B`, `WF_X86_CPUID`, `WF_X86_KEEP`, `WF_X86_PAUSE`,
  `WF_X86_PREFETCHNTA`, `WF_X86_XGETBV`
- c_wavefront_opt_ir.h, used by interp b2_interp b1 emit in opt b1-test b2-test: `WF_IR_RMW_ADD`, `WF_IR_RMW_AND`, `WF_IR_RMW_OR`, `WF_IR_RMW_SUB`,
  `WF_IR_RMW_XOR`, `WF_X86_HLT`
- c_wavefront_opt_ir.h, used by verify b1 in opt b1-test b2-test: `WF_IR_MO_ACQUIRE`, `WF_IR_MO_ACQ_REL`, `WF_IR_MO_CONSUME`, `WF_IR_MO_NONE`,
  `WF_IR_MO_RELEASE`, `WF_X86_LAST_UN`
- c_wavefront_opt_ir.h, used by interp b2_verify b2_interp b1 b2 emit in opt b1-test b2-test enc-test: `WF_IR_ABI_X87`, `WF_IR_ICMP_SGT`,
  `WF_IR_ICMP_SLE`, `WF_IR_ICMP_UGT`, `WF_IR_ICMP_ULE`
- c_wavefront_opt_ir.h, used by mop interp b2 in opt b1-test b2-test enc-test: `WF_IR_TY_K16`, `WF_IR_TY_K32`, `WF_IR_TY_K64`, `WF_IR_TY_K8`
- c_wavefront_opt_ir.h, used by mop verify interp b2_verify b2_interp b1 b2 emit in opt b1-test b2-test enc-test: `WF_IR_TY_AGG`, `WF_IR_TY_I128`,
  `WF_IR_TY_V128`, `WF_IR_TY_VOID`
- c_wavefront_opt_ir.h, used by verify interp b2_verify b1 b2 in opt b1-test b2-test enc-test: `WF_IR_OP_VEC_BIN`, `WF_IR_OP_VEC_UN`,
  `WF_IR_OP_X86_BIN`, `WF_IR_OP_X86_UN`
- c_wavefront_opt_ir.h, used by verify interp recognize b2_verify b1 b2 emit in opt b1-test b2-test enc-test: `WF_IR_OP_CALL`, `WF_IR_OP_CALL_IND`,
  `WF_IR_OP_COUNT`, `WF_IR_OP_INDIRECT_BR`
- c_wavefront_opt_ir.h, used by b2_verify b2_interp b1 b2 emit in opt b1-test b2-test enc-test: `WF_IR_ABI_EMPTY`, `WF_IR_ABI_INT`, `WF_IR_ABI_VEC16`
- c_wavefront_opt_ir.h, used by emit in opt b2-test: `WF_X86_PREFETCHT0`, `WF_X86_PREFETCHT1`, `WF_X86_PREFETCHT2`
- c_wavefront_opt_ir.h, used by interp b2_verify b2_interp b1 b2 in opt b1-test b2-test enc-test: `WF_IR_ICMP_SGE`, `WF_IR_ICMP_SLT`, `WF_IR_ICMP_ULT`
- c_wavefront_opt_ir.h, used by interp recognize b2_verify b2_interp b1 b2 in opt b1-test b2-test enc-test: `WF_IR_OP_INTTOPTR`, `WF_IR_OP_SREM`,
  `WF_IR_OP_UDIV`
- c_wavefront_opt_ir.h, used by mop verify interp recognize b2_verify b2_interp b1 in opt b1-test b2-test enc-test: `WF_IR_TY_I1`, `WF_IR_TY_I16`,
  `WF_IR_TY_I8`
- c_wavefront_opt_ir.h, used by b2_verify b2_interp b2 emit in opt b1-test b2-test enc-test: `WF_IR_ABI_INT_INT`, `WF_IR_ABI_SSE`
- c_wavefront_opt_ir.h, used by interp b1 codegen in opt b1-test b2-test: `WF_IR_SYM_GLOBAL_BSS`, `WF_IR_SYM_GLOBAL_RODATA`
- c_wavefront_opt_ir.h, used by interp recognize b2_verify b2 in opt b1-test b2-test enc-test: `WF_IR_OP_MEMMOVE`, `WF_IR_OP_VBROADCAST`
- c_wavefront_opt_ir.h, used by mop b1 in opt b1-test b2-test enc-test: `WF_VEC_PSHUFB`, `WF_VEC_SHA256MSG2`
- c_wavefront_opt_ir.h, used by mop b1 emit in opt b1-test b2-test enc-test: `WF_VEC_PMOVMSKB`, `WF_VEC_PSHUFD`
- c_wavefront_opt_ir.h, used by mop interp b1 emit in opt b1-test b2-test enc-test: `WF_VEC_FROM_INT`, `WF_VEC_TO_INT`
- c_wavefront_opt_ir.h, used by mop verify in opt b1-test b2-test enc-test: `WF_VEC_SPLATSD`, `WF_VEC_SPLATSS`
- c_wavefront_opt_ir.h, used by mop verify interp b1 emit in opt b1-test b2-test enc-test: `WF_VEC_FROM_FP`, `WF_VEC_TO_FP`
- c_wavefront_opt_ir.h, used by mop verify interp b2_verify b2_interp b2 emit in opt b1-test b2-test enc-test: `WF_IR_TY_V256`, `WF_IR_TY_V512`
- c_wavefront_opt_ir.h, used by mop verify interp recognize b1 in opt b1-test b2-test enc-test: `WF_IR_TY_I32`, `WF_IR_TY_PTR`
- c_wavefront_opt_ir.h, used by mop verify interp recognize b2_interp b1 b2 emit in opt b1-test b2-test enc-test: `WF_IR_TY_F32`, `WF_IR_TY_F64`
- c_wavefront_opt_ir.h, used by verify b2_verify b2_interp b1 b2 emit in opt b1-test b2-test enc-test: `WF_IR_ABI_VEC32`, `WF_IR_ABI_VEC64`
- c_wavefront_opt_ir.h, used by verify emit in opt b1-test b2-test: `WF_IR_RMW_COUNT`, `WF_VEC_SHAPE_STORE`
- c_wavefront_opt_ir.h, used by verify interp b1 emit in opt b1-test b2-test: `WF_X86_SQRT`, `WF_X86_VPCMPUB`
- c_wavefront_opt_ir.h, used by verify interp b2_interp b2 emit in opt b1-test b2-test enc-test: `WF_VEC_SHAPE_CMP`, `WF_VEC_SHAPE_KTEST`
- c_wavefront_opt_ir.h, used by verify interp b2_interp emit in opt b1-test b2-test: `WF_VEC_SHAPE_LOAD`, `WF_VEC_SHAPE_PACK`
- c_wavefront_opt_ir.h, used by verify interp b2_verify b2 in opt b1-test b2-test enc-test: `WF_IR_OP_VEC_CMP`, `WF_IR_OP_VEC_TER`
- c_wavefront_opt_ir.h, used by interp b1 in opt b1-test b2-test: `WF_IR_SYM_GLOBAL_DATA`
- c_wavefront_opt_ir.h, used by interp b1 emit codegen in opt b1-test b2-test: `WF_IR_SYM_GLOBAL_EXTERN`
- c_wavefront_opt_ir.h, used by interp b2_interp emit in opt b1-test b2-test: `WF_IR_RMW_NAND`
- c_wavefront_opt_ir.h, used by interp recognize b2_verify b1 b2 emit in opt b1-test b2-test enc-test: `WF_IR_OP_BR_TABLE`
- c_wavefront_opt_ir.h, used by interp recognize b2_verify b2_interp b2 in opt b1-test b2-test enc-test: `WF_IR_OP_FMA`
- c_wavefront_opt_ir.h, used by mop b2_verify in opt b1-test b2-test enc-test: `WF_VEC_KALL`
- c_wavefront_opt_ir.h, used by mop emit in opt b1-test b2-test enc-test: `WF_VEC_HALF`
- c_wavefront_opt_ir.h, used by mop interp b2_verify b2 in opt b1-test b2-test enc-test: `WF_VEC_KANY`
- c_wavefront_opt_ir.h, used by mop interp recognize b2_verify b2_interp b1 b2 emit in opt b1-test b2-test enc-test: `WF_IR_TY_F80`
- c_wavefront_opt_ir.h, used by mop verify interp b2_verify b2_interp b1 emit in opt b1-test b2-test enc-test: `WF_VEC_COUNT`
- c_wavefront_opt_ir.h, used by mop verify interp recognize b2_verify b1 b2 in opt b1-test b2-test enc-test: `WF_IR_TY_I64`
- c_wavefront_opt_ir.h, used by verify b2 in opt b1-test b2-test enc-test: `WF_X86_LAST_BIN`
- c_wavefront_opt_ir.h, used by verify b2_interp emit in opt b1-test b2-test: `WF_X86_COUNT`
- c_wavefront_opt_ir.h, used by verify b2_verify in opt b1-test b2-test: `WF_VEC_SHAPE_COUNT`
- c_wavefront_opt_ir.h, used by verify b2_verify b1 b2 in opt b1-test b2-test enc-test: `WF_IR_ICMP_COUNT`
- c_wavefront_opt_ir.h, used by verify b2_verify b2 in opt b1-test b2-test enc-test: `WF_IR_FCMP_COUNT`
- c_wavefront_opt_ir.h, used by verify b2_verify b2_interp b2 emit in opt b1-test b2-test enc-test: `WF_IR_ABI_NONE`
- c_wavefront_opt_ir.h, used by verify interp b1 in opt b1-test b2-test: `WF_IR_TY_COUNT`
- c_wavefront_opt_ir.h, used by verify interp b1 b2 in opt b1-test b2-test enc-test: `WF_IR_OP_INVALID`
- c_wavefront_opt_ir.h, used by verify interp b1 codegen in opt b1-test b2-test: `WF_IR_SYM_FUNC_EXTERN`
- c_wavefront_opt_ir.h, used by verify interp b2 in opt b1-test b2-test enc-test: `WF_IR_OP_SSA_READ`
- c_wavefront_opt_ir.h, used by verify interp b2_interp in opt b1-test b2-test: `WF_VEC_SHAPE_BLEND`
- c_wavefront_opt_ir.h, used by verify interp b2_interp b1 codegen in opt b1-test b2-test: `WF_IR_SYM_FUNC_DEF`
- c_wavefront_opt_ir.h, used by verify interp b2_interp b1 emit in opt b1-test b2-test: `WF_X86_CVTSS2SI`
- c_wavefront_opt_ir.h, used by verify interp b2_verify b1 b2 emit in opt b1-test b2-test enc-test: `WF_IR_RMW_XCHG`
- c_wavefront_opt_ir.h, used by verify interp b2_verify b2_interp b2 emit in opt b1-test b2-test enc-test: `WF_VEC_SHAPE_GATHER`
- c_wavefront_opt_ir.h, used by verify interp b2_verify b2_interp emit in opt b1-test b2-test: `WF_VEC_SHAPE_SCATTER`
- c_wavefront_opt_ir.h, used by verify interp recognize b2_verify b2_interp b1 b2 in opt b1-test b2-test enc-test: `WF_IR_OP_ATOMIC_STORE`

### ir: macros

- c_wavefront_opt_ir.c, used by verify in opt b1-test b2-test: `BUSTER_WF_OPT_METRIC_ADD`, `BUSTER_WF_OPT_METRIC_MAX`
- c_wavefront_opt_ir.h, used by b1 in opt b1-test: `BUSTER_WF_IR_ABI_AT16`, `BUSTER_WF_IR_ABI_AT8`, `BUSTER_WF_IR_FN_RETURNS_AGG`,
  `BUSTER_WF_IR_FN_STATIC`, `BUSTER_WF_IR_F_FP_CONTRACT_FAST`, `BUSTER_WF_IR_F_IMPLICIT_HELPER`, `BUSTER_WF_IR_F_MO_MASK`,
  `BUSTER_WF_IR_SSA_READ_TAG`, `BUSTER_WF_IR_SYM_NONE`, `BUSTER_WF_IR_SYM_RETURNS_TWICE`, `BUSTER_WF_IR_SYM_STATIC`, `BUSTER_WF_SSA_VAR_DECLARED`
- c_wavefront_opt_ir.h, used by verify b1 in opt b1-test b2-test: `BUSTER_WF_IR_F_ATOMIC_WEAK`, `BUSTER_WF_IR_F_FP_FENV`, `BUSTER_WF_IR_F_WRAP`,
  `BUSTER_WF_IR_PIECE`, `BUSTER_WF_IR_SYM_SIGNATURE_KNOWN`
- c_wavefront_opt_ir.h, used by verify in opt b1-test b2-test: `BUSTER_WF_BB_ADDR_TAKEN`, `BUSTER_WF_IR_FN_LEAF`, `BUSTER_WF_IR_F_FP_CONTRACT_MASK`,
  `BUSTER_WF_IR_F_RANGE_PROVED`
- c_wavefront_opt_ir.h, used by b2 in opt b1-test b2-test enc-test: `BUSTER_WF_BB_IRREDUCIBLE`, `BUSTER_WF_IR_CALL_SIGNED_MASK`,
  `BUSTER_WF_IR_OP_LIST`
- c_wavefront_opt_ir.h, used by verify interp in opt b1-test b2-test: `BUSTER_WF_IR_F_EXACT`, `BUSTER_WF_IR_F_NSW`, `BUSTER_WF_IR_F_NUW`
- c_wavefront_opt_ir.h, used by b2_verify b1 b2 in opt b1-test b2-test enc-test: `BUSTER_WF_IR_CALL_SIGNED_SHIFT`, `BUSTER_WF_IR_RET_SIGNED`
- c_wavefront_opt_ir.h, used by b1 b2 in opt b1-test b2-test enc-test: `BUSTER_WF_IR_SYM_ADDRESS_FIRST`
- c_wavefront_opt_ir.h, used by b1 emit codegen in opt b1-test b2-test: `BUSTER_WF_IR_SYM_TLS`
- c_wavefront_opt_ir.h, used by b2_interp b1 in opt b1-test b2-test: `BUSTER_WF_IR_BB_NONE`
- c_wavefront_opt_ir.h, used by interp in b1-test b2-test: `BUSTER_WF_IR_SYM_PAGE_END_GUARD`
- c_wavefront_opt_ir.h, used by interp b2_interp b1 in opt b1-test b2-test: `BUSTER_WF_IR_FN_VARIADIC`
- c_wavefront_opt_ir.h, used by mop in opt b1-test b2-test enc-test: `BUSTER_WF_VEC_LIST`
- c_wavefront_opt_ir.h, used by recognize in b1-test: `BUSTER_WF_IR_F_FP_CONTRACT_SHIFT`
- c_wavefront_opt_ir.h, used by recognize b1 in opt b1-test: `BUSTER_WF_IR_F_FP_CONTRACT_OFF`
- c_wavefront_opt_ir.h, used by recognize b2 in opt b1-test b2-test enc-test: `BUSTER_WF_IR_FN_HAS_IRREDUCIBLE`
- c_wavefront_opt_ir.h, used by verify b2_interp b1 emit in opt b1-test b2-test: `BUSTER_WF_IR_FN_RETURNS_IN_MEMORY`
- c_wavefront_opt_ir.h, used by verify b2_verify b1 b2 in opt b1-test b2-test enc-test: `BUSTER_WF_IR_CALL_MAYBE_VARIADIC`
- c_wavefront_opt_ir.h, used by verify b2_verify b2_interp b1 b2 emit in opt b1-test b2-test enc-test: `BUSTER_WF_IR_CALL_ABI_SHIFT`
- c_wavefront_opt_ir.h, used by verify interp b2_interp b1 b2 in opt b1-test b2-test enc-test: `BUSTER_WF_IR_SYSCALL_ARGS`
- c_wavefront_opt_ir.h, used by verify interp b2_verify b2_interp b1 b2 emit in opt b1-test b2-test enc-test: `BUSTER_WF_IR_ABI_SHIFT`
- c_wavefront_opt_ir.h, used by verify interp recognize b2_verify b2_interp b1 b2 in opt b1-test b2-test enc-test: `BUSTER_WF_IR_F_VOLATILE`
- c_wavefront_opt_ir.h, used by verify interp recognize b2_verify b2_interp b1 b2 emit in opt b1-test b2-test enc-test: `BUSTER_WF_IR_VAL_NONE`
- c_wavefront_opt_ir.h, used by verify recognize b1 in opt b1-test b2-test: `BUSTER_WF_IR_F_FP_FAST`
- c_wavefront_opt_ir.h, used by verify recognize b2 in opt b1-test b2-test enc-test: `BUSTER_WF_IR_FN_ACYCLIC`

### ir: tables

- c_wavefront_opt_ir.c, used by verify in opt b1-test b2-test: `wf_ir_op_operand_tbl`, `wf_ir_op_result_tbl`, `wf_ir_op_traits`
- c_wavefront_opt_ir.c, used by b1 in opt b1-test: `wf_ir_op_special_tbl`
- c_wavefront_opt_ir.c, used by recognize in b1-test: `wf_ir_op_remap_tbl`
- c_wavefront_opt_ir.c, used by verify b2 emit in opt b1-test b2-test enc-test: `wf_ir_vec_sse`
- c_wavefront_opt_ir.c, used by verify interp b2_verify b2 in opt b1-test b2-test enc-test: `wf_ir_op_operand_count_tbl`
- c_wavefront_opt_ir.c, used by verify interp b2_verify b2_interp b2 in opt b1-test b2-test enc-test: `wf_ir_vec_lanes`
- c_wavefront_opt_ir.c, used by verify interp b2_verify b2_interp b2 emit in opt b1-test b2-test enc-test: `wf_ir_vec_shapes`

## mop

17 inline functions, 9 types, 100 fields, 398 enumerators, 65 macros, 4 tables.

### mop: inline functions

- c_wavefront_opt_b2_layout.h, used by b2_verify b2 emit in opt b1-test b2-test enc-test: `wf_b2_copy_piece`, `wf_b2_pack_cc_scale`,
  `wf_b2_type_rclass`, `wf_b2_type_width`
- c_wavefront_opt_b2_layout.h, used by b2 in opt b1-test b2-test enc-test: `wf_b2_make_reg`, `wf_b2_reg_lane`
- c_wavefront_opt_b2_layout.h, used by b2 emit in opt b1-test b2-test enc-test: `wf_b2_frame_add`
- c_wavefront_opt_b2_layout.h, used by b2_interp emit in opt b1-test b2-test: `wf_b2_unpack_cc`
- c_wavefront_opt_b2_layout.h, used by b2_verify b2 in opt b1-test b2-test enc-test: `wf_b2_wide_pack`
- c_wavefront_opt_b2_layout.h, used by b2_verify b2_interp in opt b1-test b2-test: `wf_b2_unpack_scale`
- c_wavefront_opt_b2_layout.h, used by b2_verify b2_interp b2 emit in opt b1-test b2-test enc-test: `wf_b2_reg_rclass`
- c_wavefront_opt_vec.h, used by emit in opt b2-test: `wf_vi_cs`, `wf_vi_has`, `wf_vi_of`, `wf_vi_op`, `wf_vi_repeat_low`
- c_wavefront_opt_vec.h, used by verify in opt b1-test b2-test: `wf_vi_has_vec`

### mop: types

- c_wavefront_opt_b2_layout.h, used by b2 in opt b1-test b2-test enc-test: `WfOptB2EntryLoc`, `WfOptPhysCert`
- c_wavefront_opt_b2_layout.h, used by b2 in b2-test: `WfOptMopBinFuncHdr`, `WfOptMopBinHdr`
- c_wavefront_opt_b2_layout.h, used by codegen in opt: `WfOptB2FuncOut`, `WfOptB2VerifyErr`
- c_wavefront_opt_b2_layout.h, used by b2 enc emit codegen in opt b1-test b2-test enc-test: `WfOptPhysMop`
- c_wavefront_opt_b2_layout.h, used by b2_interp in b1-test b2-test: `WfOptMopOp`
- c_wavefront_opt_b2_layout.h, used by b2_verify b2 in opt b1-test b2-test enc-test: `WfOptMop`

### mop: fields

- c_wavefront_opt_b2_layout.h, used by b2_verify b2 in opt b1-test b2-test enc-test: `WfOptB2EntryLoc.reg`, `WfOptB2EntryLoc.slot`,
  `WfOptB2EntryLoc.val`, `WfOptB2FuncOut.bb_entries`, `WfOptB2FuncOut.bb_entry_cnt`, `WfOptB2FuncOut.bb_entry_off`, `WfOptB2FuncOut.bb_entry_total`,
  `WfOptB2FuncOut.bb_vmop_cnt`, `WfOptB2FuncOut.bb_vmop_off`, `WfOptB2FuncOut.folded_away`, `WfOptB2FuncOut.live_in_bits`,
  `WfOptB2FuncOut.live_in_stride_u64`, `WfOptB2FuncOut.live_in_use_bitset`, `WfOptB2FuncOut.live_in_xbb_count`, `WfOptB2FuncOut.live_in_xbb_val`,
  `WfOptB2FuncOut.rpo_num`, `WfOptB2FuncOut.spill_slot_count`, `WfOptB2FuncOut.val_count`, `WfOptB2FuncOut.vmop_count`,
  `WfOptB2FuncOut.wide_slot_first`, `WfOptMop.aux`, `WfOptMop.cc_scale`, `WfOptMop.disp`, `WfOptMop.flags`, `WfOptMop.op`, `WfOptMop.v_dst`,
  `WfOptMop.v_src0`, `WfOptMop.v_src1`, `WfOptMop.v_src2`, `WfOptMop.width`
- c_wavefront_opt_b2_layout.h, used by b2 in b2-test: `WfOptMopBinFuncHdr.block_count`, `WfOptMopBinFuncHdr.edge_mop_count`,
  `WfOptMopBinFuncHdr.flags`, `WfOptMopBinFuncHdr.frame_bytes`, `WfOptMopBinFuncHdr.pmop_count`, `WfOptMopBinFuncHdr.spill_slot_count`,
  `WfOptMopBinFuncHdr.succ_count`, `WfOptMopBinFuncHdr.sym_id`, `WfOptMopBinHdr.crc32c`, `WfOptMopBinHdr.func_count`, `WfOptMopBinHdr.magic0`,
  `WfOptMopBinHdr.magic1`, `WfOptMopBinHdr.str_used`, `WfOptMopBinHdr.sym_count`, `WfOptMopBinHdr.total_blocks`, `WfOptMopBinHdr.total_edge_mops`,
  `WfOptMopBinHdr.total_pmops`, `WfOptMopBinHdr.version`
- c_wavefront_opt_b2_layout.h, used by b2_verify b2_interp b2 emit in opt b1-test b2-test enc-test: `WfOptB2FuncOut.bb_pmop_cnt`,
  `WfOptB2FuncOut.bb_pmop_off`, `WfOptB2FuncOut.callee_saved_mask`, `WfOptB2FuncOut.edge_mop_cnt`, `WfOptB2FuncOut.edge_mop_count`,
  `WfOptB2FuncOut.edge_mop_off`, `WfOptB2FuncOut.edge_mops`, `WfOptB2FuncOut.frame_bytes`, `WfOptB2FuncOut.pmops`, `WfOptB2FuncOut.wide_bytes`,
  `WfOptB2FuncOut.wide_slot_count`, `WfOptPhysMop.cc_scale`, `WfOptPhysMop.dst_reg`, `WfOptPhysMop.idx_reg`, `WfOptPhysMop.src0_reg`,
  `WfOptPhysMop.src1_reg`
- c_wavefront_opt_b2_layout.h, used by b2 in opt b1-test b2-test enc-test: `WfOptB2EntryLoc.pad0`, `WfOptB2FuncOut.block_count`,
  `WfOptB2FuncOut.func_idx`, `WfOptB2FuncOut.inst_count`, `WfOptB2FuncOut.live_inst_count`, `WfOptB2FuncOut.live_words`, `WfOptB2FuncOut.loop_depth`,
  `WfOptB2FuncOut.scratch_slot`
- c_wavefront_opt_b2_layout.h, used by b2_verify in opt b1-test b2-test: `WfOptB2FuncOut.live_in_cnt`, `WfOptB2FuncOut.live_in_off`,
  `WfOptB2FuncOut.live_in_vals`, `WfOptB2VerifyErr.bb_idx`, `WfOptB2VerifyErr.func_idx`, `WfOptPhysCert.slot`
- c_wavefront_opt_b2_layout.h, used by b2_verify b2 emit in opt b1-test b2-test enc-test: `WfOptB2FuncOut.has_masks`, `WfOptB2FuncOut.layout`,
  `WfOptB2FuncOut.pmop_count`, `WfOptB2FuncOut.rpo_count`, `WfOptB2FuncOut.rpo_order`
- c_wavefront_opt_b2_layout.h, used by b2_verify b2_interp b2 in opt b1-test b2-test enc-test: `WfOptB2FuncOut.edge_certs`,
  `WfOptB2FuncOut.live_bits`, `WfOptB2FuncOut.pcerts`, `WfOptB2FuncOut.static_alloca_bytes`, `WfOptB2FuncOut.vmops`
- c_wavefront_opt_b2_layout.h, used by b2_verify codegen in opt b1-test b2-test: `WfOptB2VerifyErr.item_idx`, `WfOptB2VerifyErr.msg`,
  `WfOptB2VerifyErr.ok`, `WfOptB2VerifyErr.stage`
- c_wavefront_opt_b2_layout.h, used by b2_verify b2_interp in opt b1-test b2-test: `WfOptMop.ir_id`, `WfOptPhysCert.val`, `WfOptPhysCert.vmop`
- c_wavefront_opt_b2_layout.h, used by b2_verify b2_interp b2 enc emit in opt b1-test b2-test enc-test: `WfOptPhysMop.disp`, `WfOptPhysMop.flags`,
  `WfOptPhysMop.imm32`
- c_wavefront_opt_b2_layout.h, used by b2_verify b2_interp b2 emit codegen in opt b1-test b2-test enc-test: `WfOptPhysMop.width`
- c_wavefront_opt_b2_layout.h, used by b2_verify b2_interp b2 enc emit codegen in opt b1-test b2-test enc-test: `WfOptPhysMop.op`

### mop: enumerators

- c_wavefront_opt_b2_layout.h, used by b2_verify b2_interp b2 enc emit in opt b1-test b2-test enc-test: `WF_MOP2_ADD_RI`, `WF_MOP2_ADD_RM`,
  `WF_MOP2_ADD_RR`, `WF_MOP2_AND_RI`, `WF_MOP2_AND_RM`, `WF_MOP2_AND_RR`, `WF_MOP2_CALL_IND`, `WF_MOP2_CALL_REL`, `WF_MOP2_CMOVCC`, `WF_MOP2_CMP_RI`,
  `WF_MOP2_CMP_RM`, `WF_MOP2_CMP_RR`, `WF_MOP2_FADD_RM`, `WF_MOP2_FDIV_RM`, `WF_MOP2_FMUL_RM`, `WF_MOP2_FPEXT_RM`, `WF_MOP2_FSUB_RM`,
  `WF_MOP2_I128_LO`, `WF_MOP2_JCC`, `WF_MOP2_JMP`, `WF_MOP2_JMP_IND`, `WF_MOP2_LEA_FRAME`, `WF_MOP2_LEA_RIP`, `WF_MOP2_LEA_SIB`, `WF_MOP2_LOAD`,
  `WF_MOP2_MOV_RI32`, `WF_MOP2_MOV_RI64`, `WF_MOP2_MOV_RR`, `WF_MOP2_MOV_UNDEF`, `WF_MOP2_MUL_RM`, `WF_MOP2_MUL_RR`, `WF_MOP2_NEG`, `WF_MOP2_NOT`,
  `WF_MOP2_OR_RI`, `WF_MOP2_OR_RM`, `WF_MOP2_OR_RR`, `WF_MOP2_RELOAD_LOAD`, `WF_MOP2_RET`, `WF_MOP2_RMW_ADD`, `WF_MOP2_RMW_AND`, `WF_MOP2_RMW_OR`,
  `WF_MOP2_RMW_SUB`, `WF_MOP2_RMW_XOR`, `WF_MOP2_SARX`, `WF_MOP2_SAR_RI`, `WF_MOP2_SETCC`, `WF_MOP2_SEXT_RM`, `WF_MOP2_SEXT_RR`, `WF_MOP2_SHLX`,
  `WF_MOP2_SHL_RI`, `WF_MOP2_SHRX`, `WF_MOP2_SHR_RI`, `WF_MOP2_SITOFP_RM`, `WF_MOP2_SITOFP_RR`, `WF_MOP2_SPILL_STORE`, `WF_MOP2_STORE`,
  `WF_MOP2_STORE_MI`, `WF_MOP2_SUB_RI`, `WF_MOP2_SUB_RM`, `WF_MOP2_SUB_RR`, `WF_MOP2_TEST_RR`, `WF_MOP2_XCHG_RR`, `WF_MOP2_XOR_RI`, `WF_MOP2_XOR_RM`,
  `WF_MOP2_XOR_RR`, `WF_MOP2_ZEXT_RM`, `WF_MOP2_ZEXT_RR`
- c_wavefront_opt_b2_layout.h, used by b2_verify b2_interp b2 emit in opt b1-test b2-test enc-test: `WF_B2_RC_XMM`, `WF_MOP2_ALL_DYN`,
  `WF_MOP2_ARG_MOV`, `WF_MOP2_ATOMIC_CAS`, `WF_MOP2_ATOMIC_LOAD`, `WF_MOP2_ATOMIC_RMW`, `WF_MOP2_ATOMIC_STORE`, `WF_MOP2_COPY`, `WF_MOP2_FENCE`,
  `WF_MOP2_FILL`, `WF_MOP2_FMA`, `WF_MOP2_FNEG`, `WF_MOP2_FPTOUI`, `WF_MOP2_HOME_MOV`, `WF_MOP2_I128_HI`, `WF_MOP2_I128_MAKE`, `WF_MOP2_IDIV`,
  `WF_MOP2_INLINE_ASM`, `WF_MOP2_IREM`, `WF_MOP2_JMP_TABLE`, `WF_MOP2_LEA_BLOCK`, `WF_MOP2_MASK_IN`, `WF_MOP2_MEMCPY`, `WF_MOP2_MEMMOVE`,
  `WF_MOP2_MEMSET`, `WF_MOP2_MOV_FCONST`, `WF_MOP2_PARAM_IN`, `WF_MOP2_RESULT`, `WF_MOP2_STK_ARG`, `WF_MOP2_UDIV`, `WF_MOP2_UITOFP`, `WF_MOP2_UREM`,
  `WF_MOP2_VA_ARG`, `WF_MOP2_VA_COPY`, `WF_MOP2_VA_END`, `WF_MOP2_VA_START`, `WF_MOP2_VBROADCAST`, `WF_MOP2_VEC`, `WF_MOP2_VEXTRACT`,
  `WF_MOP2_VINSERT`, `WF_MOP2_VLOAD_PAGE`, `WF_MOP2_WIDE`, `WF_MOP2_X86`, `WF_MOP2_X86_SYS`
- c_wavefront_opt_b2_layout.h, used by b2_verify b2_interp b2 enc in opt b1-test b2-test enc-test: `WF_MOP2_ANDN`, `WF_MOP2_BITCAST`, `WF_MOP2_BLSI`,
  `WF_MOP2_BLSR`, `WF_MOP2_FADD_RR`, `WF_MOP2_FDIV_RR`, `WF_MOP2_FMUL_RR`, `WF_MOP2_FPEXT_RR`, `WF_MOP2_FPTOSI`, `WF_MOP2_FPTRUNC`, `WF_MOP2_FSUB_RR`,
  `WF_MOP2_MUL_RI`, `WF_MOP2_TRUNC`, `WF_MOP2_UCOMIS_RR`, `WF_MOP2_UD2`
- c_wavefront_opt_b2_layout.h, used by b2_interp b2 emit in opt b1-test b2-test enc-test: `WF_B2_RC_K`
- c_wavefront_opt_b2_layout.h, used by b2_interp b2 enc in opt b1-test b2-test enc-test: `WF_MOP2_OP_COUNT`
- c_wavefront_opt_b2_layout.h, used by b2_interp enc in opt b1-test b2-test enc-test: `WF_MOP2_TEST_RI`
- c_wavefront_opt_b2_layout.h, used by b2_interp enc emit in opt b1-test b2-test enc-test: `WF_MOP2_UCOMIS_RM`
- c_wavefront_opt_b2_layout.h, used by b2_verify in opt b1-test b2-test: `WF_B2_RC_NONE`
- c_wavefront_opt_b2_layout.h, used by b2_verify b2_interp b2 in opt b1-test b2-test enc-test: `WF_B2_RC_GPR`
- c_wavefront_opt_b2_layout.h, used by b2_verify b2_interp enc emit in opt b1-test b2-test enc-test: `WF_MOP2_NOP`
- c_wavefront_opt_vec.h, used by enc in opt b2-test enc-test: `WF_VF_BW`, `WF_VF_DQ`, `WF_VF_F`, `WF_VF_NONE`, `WF_VF_VBMI`, `WF_VF_VBMI2`,
  `WF_VI_ABS_B`, `WF_VI_ABS_D`, `WF_VI_ABS_Q`, `WF_VI_ABS_W`, `WF_VI_ADD_B`, `WF_VI_ADD_D`, `WF_VI_ADD_PD`, `WF_VI_ADD_PS`, `WF_VI_ADD_Q`,
  `WF_VI_ADD_W`, `WF_VI_ALIGN_D`, `WF_VI_ALIGN_Q`, `WF_VI_ANDN_D`, `WF_VI_ANDN_Q`, `WF_VI_AND_D`, `WF_VI_AND_Q`, `WF_VI_BLEND_B`, `WF_VI_BLEND_D`,
  `WF_VI_BLEND_Q`, `WF_VI_BLEND_W`, `WF_VI_CMP_PD`, `WF_VI_CMP_PS`, `WF_VI_CMP_SB`, `WF_VI_CMP_SD`, `WF_VI_CMP_SQ`, `WF_VI_CMP_SW`, `WF_VI_CMP_UB`,
  `WF_VI_CMP_UD`, `WF_VI_CMP_UQ`, `WF_VI_CMP_UW`, `WF_VI_COMPRESS_B`, `WF_VI_COMPRESS_D`, `WF_VI_COMPRESS_Q`, `WF_VI_COMPRESS_W`, `WF_VI_DIV_PD`,
  `WF_VI_DIV_PS`, `WF_VI_DOT_WD`, `WF_VI_EXPAND_B`, `WF_VI_EXPAND_D`, `WF_VI_EXPAND_Q`, `WF_VI_EXPAND_W`, `WF_VI_FROM_K_B`, `WF_VI_FROM_K_D`,
  `WF_VI_FROM_K_Q`, `WF_VI_FROM_K_W`, `WF_VI_GATHER_DD`, `WF_VI_GATHER_DQ`, `WF_VI_GATHER_QD`, `WF_VI_GATHER_QQ`, `WF_VI_K_ADD`, `WF_VI_K_AND`,
  `WF_VI_K_ANDN`, `WF_VI_K_FROM_G`, `WF_VI_K_NOT`, `WF_VI_K_OR`, `WF_VI_K_SHL`, `WF_VI_K_SHR`, `WF_VI_K_TEST`, `WF_VI_K_TO_G`, `WF_VI_K_UNPACK`,
  `WF_VI_LOAD_4`, `WF_VI_LOAD_8`, `WF_VI_LOAD_B`, `WF_VI_LOAD_D`, `WF_VI_LOAD_W`, `WF_VI_MADD132_PD`, `WF_VI_MADD132_PS`, `WF_VI_MADD213_PD`,
  `WF_VI_MADD213_PS`, `WF_VI_MADD231_PD`, `WF_VI_MADD231_PS`, `WF_VI_MAX_PD`, `WF_VI_MAX_PS`, `WF_VI_MAX_SB`, `WF_VI_MAX_SD`, `WF_VI_MAX_SQ`,
  `WF_VI_MAX_SW`, `WF_VI_MAX_UB`, `WF_VI_MAX_UD`, `WF_VI_MAX_UQ`, `WF_VI_MAX_UW`, `WF_VI_MIN_PD`, `WF_VI_MIN_PS`, `WF_VI_MIN_SB`, `WF_VI_MIN_SD`,
  `WF_VI_MIN_SQ`, `WF_VI_MIN_SW`, `WF_VI_MIN_UB`, `WF_VI_MIN_UD`, `WF_VI_MIN_UQ`, `WF_VI_MIN_UW`, `WF_VI_MOV_B`, `WF_VI_MOV_D`, `WF_VI_MOV_W`,
  `WF_VI_MSUB132_PD`, `WF_VI_MSUB132_PS`, `WF_VI_MSUB213_PD`, `WF_VI_MSUB213_PS`, `WF_VI_MSUB231_PD`, `WF_VI_MSUB231_PS`, `WF_VI_MULHI_SW`,
  `WF_VI_MULHI_UW`, `WF_VI_MUL_D`, `WF_VI_MUL_PD`, `WF_VI_MUL_PS`, `WF_VI_MUL_Q`, `WF_VI_MUL_SDQ`, `WF_VI_MUL_UDQ`, `WF_VI_MUL_W`,
  `WF_VI_NMADD132_PD`, `WF_VI_NMADD132_PS`, `WF_VI_NMADD213_PD`, `WF_VI_NMADD213_PS`, `WF_VI_NMADD231_PD`, `WF_VI_NMADD231_PS`, `WF_VI_NMSUB132_PD`,
  `WF_VI_NMSUB132_PS`, `WF_VI_NMSUB213_PD`, `WF_VI_NMSUB213_PS`, `WF_VI_NMSUB231_PD`, `WF_VI_NMSUB231_PS`, `WF_VI_OR_D`, `WF_VI_OR_Q`,
  `WF_VI_PD_TO_PS`, `WF_VI_PD_TO_SD`, `WF_VI_PD_TO_SQ`, `WF_VI_PD_TO_UD`, `WF_VI_PD_TO_UQ`, `WF_VI_PERM2I_B`, `WF_VI_PERM2I_D`, `WF_VI_PERM2I_Q`,
  `WF_VI_PERM2I_W`, `WF_VI_PERM2T_B`, `WF_VI_PERM2T_D`, `WF_VI_PERM2T_Q`, `WF_VI_PERM2T_W`, `WF_VI_PERM_B`, `WF_VI_PERM_D`, `WF_VI_PERM_Q`,
  `WF_VI_PERM_W`, `WF_VI_PS_TO_PD`, `WF_VI_PS_TO_SD`, `WF_VI_PS_TO_SQ`, `WF_VI_PS_TO_UD`, `WF_VI_PS_TO_UQ`, `WF_VI_PUT_16`, `WF_VI_PUT_32`,
  `WF_VI_REPEAT_B`, `WF_VI_REPEAT_D`, `WF_VI_REPEAT_GB`, `WF_VI_REPEAT_GD`, `WF_VI_REPEAT_GW`, `WF_VI_REPEAT_W`, `WF_VI_ROUND_PD`, `WF_VI_ROUND_PS`,
  `WF_VI_SARI_D`, `WF_VI_SARI_Q`, `WF_VI_SARI_W`, `WF_VI_SARV_D`, `WF_VI_SARV_Q`, `WF_VI_SARV_W`, `WF_VI_SCATTER_DD`, `WF_VI_SCATTER_DQ`,
  `WF_VI_SCATTER_QD`, `WF_VI_SCATTER_QQ`, `WF_VI_SD_TO_PD`, `WF_VI_SD_TO_PS`, `WF_VI_SEXT_BD`, `WF_VI_SEXT_BQ`, `WF_VI_SEXT_BW`, `WF_VI_SEXT_DQ`,
  `WF_VI_SEXT_WD`, `WF_VI_SEXT_WQ`, `WF_VI_SHLI_D`, `WF_VI_SHLI_Q`, `WF_VI_SHLI_W`, `WF_VI_SHLV_D`, `WF_VI_SHLV_Q`, `WF_VI_SHLV_W`, `WF_VI_SHRI_D`,
  `WF_VI_SHRI_Q`, `WF_VI_SHRI_W`, `WF_VI_SHRV_D`, `WF_VI_SHRV_Q`, `WF_VI_SHRV_W`, `WF_VI_SHUF_B`, `WF_VI_SHUF_D`, `WF_VI_SIGNS_B`, `WF_VI_SQRT_PD`,
  `WF_VI_SQRT_PS`, `WF_VI_SQ_TO_PD`, `WF_VI_SQ_TO_PS`, `WF_VI_STORE_4`, `WF_VI_STORE_8`, `WF_VI_STORE_B`, `WF_VI_STORE_D`, `WF_VI_STORE_W`,
  `WF_VI_SUB_B`, `WF_VI_SUB_D`, `WF_VI_SUB_PD`, `WF_VI_SUB_PS`, `WF_VI_SUB_Q`, `WF_VI_SUB_W`, `WF_VI_TERN_Q`, `WF_VI_TESTN_B`, `WF_VI_TESTN_D`,
  `WF_VI_TESTN_Q`, `WF_VI_TESTN_W`, `WF_VI_TEST_B`, `WF_VI_TEST_D`, `WF_VI_TEST_Q`, `WF_VI_TEST_W`, `WF_VI_TO_GD`, `WF_VI_TO_GQ`, `WF_VI_TRUNC_DB`,
  `WF_VI_TRUNC_DW`, `WF_VI_TRUNC_QB`, `WF_VI_TRUNC_QD`, `WF_VI_TRUNC_QW`, `WF_VI_TRUNC_WB`, `WF_VI_UD_TO_PD`, `WF_VI_UD_TO_PS`, `WF_VI_UQ_TO_PD`,
  `WF_VI_UQ_TO_PS`, `WF_VI_ZEXT_BD`, `WF_VI_ZEXT_BQ`, `WF_VI_ZEXT_BW`, `WF_VI_ZEXT_DQ`, `WF_VI_ZEXT_WD`, `WF_VI_ZEXT_WQ`, `WF_VP_16`, `WF_VP_32`,
  `WF_VP_64`, `WF_VP_ALL`, `WF_VZ_DQ`, `WF_VZ_G`, `WF_VZ_PLAIN`, `WF_VZ_SHIFT`, `WF_VZ_UNPACK`
- c_wavefront_opt_vec.h, used by enc emit in opt b2-test enc-test: `WF_VI_FROM_GD`, `WF_VI_FROM_GQ`, `WF_VI_GET_16`, `WF_VI_GET_32`, `WF_VI_K_MOV`,
  `WF_VI_K_ORTEST`, `WF_VI_K_STORE`, `WF_VI_K_XNOR`, `WF_VI_K_XOR`, `WF_VI_LOAD_Q`, `WF_VI_MOV_Q`, `WF_VI_REPEAT_GQ`, `WF_VI_REPEAT_Q`,
  `WF_VI_STORE_Q`, `WF_VI_TERN_D`, `WF_VI_XOR_D`, `WF_VI_XOR_Q`, `WF_VI_ZEROUPPER`
- c_wavefront_opt_vec.h, used by emit in opt b2-test: `WF_VI_COUNT`
- c_wavefront_opt_vec.h, used by verify emit in opt b1-test b2-test: `WF_VI_NONE`

### mop: macros

- c_wavefront_opt_b2_layout.h, used by b2_verify b2_interp b2 emit in opt b1-test b2-test enc-test: `BUSTER_WF_B2_ARG_AT`, `BUSTER_WF_B2_ARG_HALF`,
  `BUSTER_WF_B2_ARG_SIGNED`, `BUSTER_WF_B2_CALL_KERNEL`, `BUSTER_WF_B2_CC_OEQ`, `BUSTER_WF_B2_GPR_R10`, `BUSTER_WF_B2_GPR_R12`, `BUSTER_WF_B2_GPR_R8`,
  `BUSTER_WF_B2_GPR_R9`, `BUSTER_WF_B2_GPR_RAX`, `BUSTER_WF_B2_GPR_RCX`, `BUSTER_WF_B2_GPR_RDI`, `BUSTER_WF_B2_GPR_RDX`, `BUSTER_WF_B2_GPR_RSI`,
  `BUSTER_WF_B2_KMASK_BASE`, `BUSTER_WF_B2_OUTGOING`, `BUSTER_WF_B2_PHYS_REG_COUNT`, `BUSTER_WF_B2_REG_NONE`, `BUSTER_WF_B2_RESULT_PAIR`,
  `BUSTER_WF_B2_RESULT_X87`, `BUSTER_WF_B2_SMALL_COPY`, `BUSTER_WF_B2_XMM_BASE`, `BUSTER_WF_PMOP_F_HAS_IMM`, `BUSTER_WF_PMOP_F_HAS_MEM`
- c_wavefront_opt_b2_layout.h, used by b2_verify b2 in opt b1-test b2-test enc-test: `BUSTER_WF_B2_SLOT_NONE`, `BUSTER_WF_PMOP_F_COPY_MASK`,
  `BUSTER_WF_PMOP_F_EDGE_MOVE`, `BUSTER_WF_PMOP_F_RELOAD_LOAD`, `BUSTER_WF_PMOP_F_SPILL_STORE`, `BUSTER_WF_VMOP_F_HAS_IMM`,
  `BUSTER_WF_VMOP_F_HAS_MEM`, `BUSTER_WF_VMOP_F_MEM_FRAME`, `BUSTER_WF_VMOP_F_MEM_RIP`, `BUSTER_WF_VMOP_F_SIDE_EFFECT`
- c_wavefront_opt_b2_layout.h, used by b2 in opt b1-test b2-test enc-test: `BUSTER_WF_B2_GPR_ALLOC_MASK`, `BUSTER_WF_B2_GPR_CALLEE_MASK`,
  `BUSTER_WF_B2_K_ALLOC_MASK`, `BUSTER_WF_B2_XMM_ALLOC_MASK`, `BUSTER_WF_VMOP_F_COMMUT`, `BUSTER_WF_VMOP_F_SPILL_FOLD`, `BUSTER_WF_VMOP_F_TWO_ADDR`
- c_wavefront_opt_b2_layout.h, used by b2_verify b2_interp emit in opt b1-test b2-test: `BUSTER_WF_B2_GPR_R15`, `BUSTER_WF_B2_GPR_RBP`,
  `BUSTER_WF_B2_GPR_RBX`, `BUSTER_WF_B2_GPR_RSP`, `BUSTER_WF_B2_KMASK_IN`
- c_wavefront_opt_b2_layout.h, used by b2 in b2-test: `BUSTER_WF_MOP_BIN_MAGIC0`, `BUSTER_WF_MOP_BIN_MAGIC1`, `BUSTER_WF_MOP_BIN_VERSION`
- c_wavefront_opt_b2_layout.h, used by b2_verify b2 emit in opt b1-test b2-test enc-test: `BUSTER_WF_B2_CC_UNE`, `BUSTER_WF_B2_GPR_R11`,
  `BUSTER_WF_B2_XMM_HIGH_BASE`
- c_wavefront_opt_b2_layout.h, used by b2_verify b2_interp b2 in opt b1-test b2-test enc-test: `BUSTER_WF_B2_VMOP_NONE`,
  `BUSTER_WF_PMOP_F_FOLDED_SPILL`
- c_wavefront_opt_b2_layout.h, used by b2_verify b2_interp b2 enc emit in opt b1-test b2-test enc-test: `BUSTER_WF_PMOP_F_MEM_FRAME`,
  `BUSTER_WF_PMOP_F_MEM_RIP`
- c_wavefront_opt_b2_layout.h, used by b2_verify emit in opt b1-test b2-test: `BUSTER_WF_B2_GPR_R13`, `BUSTER_WF_B2_GPR_R14`
- c_wavefront_opt_b2_layout.h, used by b2 emit in opt b1-test b2-test enc-test: `BUSTER_WF_B2_GPR_CALLER_MASK`
- c_wavefront_opt_b2_layout.h, used by emit in opt b2-test: `BUSTER_WF_B2_FRAME_MOST`
- c_wavefront_opt_vec.h, used by emit in opt b2-test: `BUSTER_WF_VI_CS_MASK`, `BUSTER_WF_VI_CS_SCALE`, `BUSTER_WF_VI_CS_ZERO`
- c_wavefront_opt_vec.h, used by enc in opt b2-test enc-test: `BUSTER_WF_VI_TABLE`
- c_wavefront_opt_vec.h, used by enc emit in opt b2-test enc-test: `BUSTER_WF_VI_OP`

### mop: tables

- c_wavefront_opt_vec.h, used by enc in opt b2-test enc-test: `wf_vi_prefix`, `wf_vi_rest`, `wf_vi_vex`
- c_wavefront_opt_vec.h, used by verify emit in opt b1-test b2-test: `wf_vi_of_vec`

## verify

2 functions.

### verify: functions

- c_wavefront_opt_verify.c, used by codegen in opt: `wf_opt_verify_func`
- c_wavefront_opt_verify.c, used by interp in b1-test b2-test: `wf_verify_sym_has_signature`

## interp

27 functions, 1 inline function, 4 types, 22 fields, 1 enumerator, 8 macros.

### interp: functions

- c_wavefront_opt_interp.c, used by b2_interp in b1-test b2-test: `wf_interp_alloc_obj`, `wf_interp_bytes_to_val`, `wf_interp_call_extern`,
  `wf_interp_close`, `wf_interp_constant`, `wf_interp_fail`, `wf_interp_fcmp`, `wf_interp_fmal`, `wf_interp_mem_read`, `wf_interp_mem_read_sh`,
  `wf_interp_mem_write`, `wf_interp_mem_write_sh`, `wf_interp_open`, `wf_interp_pop_frame`, `wf_interp_push_frame_ex`, `wf_interp_real_format`,
  `wf_interp_refuse_undef`, `wf_interp_set_result`, `wf_interp_smear_up128`, `wf_interp_syscall`, `wf_interp_trace_push`, `wf_interp_val_to_bytes`,
  `wf_interp_vec_access`, `wf_interp_vec_bytes`, `wf_interp_x86`, `wf_interp_x86_sys`, `wf_interp_x87`

### interp: inline functions

- c_wavefront_opt_interp.c, used by b2_interp in b1-test b2-test: `wf_interp_val_undef`

### interp: types

- c_wavefront_opt_interp.c, used by b2_interp in b1-test b2-test: `WfInterpState`, `WfInterpVaState`, `WfInterpVal`, `WfInterpVecAccess`

### interp: fields

- c_wavefront_opt_interp.c, used by b2_interp in b1-test b2-test: `WfInterpFrame.arg_base`, `WfInterpFrame.arg_count`, `WfInterpState.arg_stack`,
  `WfInterpState.depth`, `WfInterpState.frames`, `WfInterpState.max_steps`, `WfInterpState.mod`, `WfInterpState.res`, `WfInterpState.steps`,
  `WfInterpState.sym_addr`, `WfInterpVaState.active`, `WfInterpVaState.frame_idx`, `WfInterpVaState.magic`, `WfInterpVaState.next_arg`,
  `WfInterpVal.agg_size`, `WfInterpVal.ty`, `WfInterpVecAccess.at`, `WfInterpVecAccess.data`, `WfInterpVecAccess.data_bytes`,
  `WfInterpVecAccess.index`, `WfInterpVecAccess.index_bytes`, `WfInterpVecAccess.mask`

### interp: enumerators

- c_wavefront_opt_interp.c, used by b2_interp in b1-test b2-test: `WF_IOBJ_STACK`

### interp: macros

- c_wavefront_opt_interp.c, used by b2_interp in b1-test b2-test: `BUSTER_WF_INTERP_ARG_STACK_CAP`, `BUSTER_WF_INTERP_MAX_DEPTH`,
  `BUSTER_WF_INTERP_MAX_DYN_ALLOCA`, `BUSTER_WF_INTERP_TAG_BLOCK`, `BUSTER_WF_INTERP_TAG_EXTFN`, `BUSTER_WF_INTERP_TAG_FN`,
  `BUSTER_WF_INTERP_TAG_MASK`, `BUSTER_WF_INTERP_VA_MAGIC`

## b2_verify

3 functions.

### b2_verify: functions

- c_wavefront_opt_b2_verify.c, used by codegen in opt: `wf_b2_verify_live_dce`, `wf_b2_verify_match`, `wf_b2_verify_ra`

## capture

22 functions, 10 inline functions, 68 fields.

### capture: functions

- c_wavefront_opt.c, used by lower in opt b1-test: `wf_opt_apply_pragma_stdc_cold`, `wf_opt_capture_fn_cold`, `wf_opt_keeps_sig`,
  `wf_opt_later_tag_cold`, `wf_opt_names_in_body`, `wf_opt_own_names`, `wf_opt_parse_atomic_wf_ty_cold`, `wf_opt_record_file_decl_cold`,
  `wf_opt_record_struct_fields_cold`, `wf_opt_record_typedef_struct_cold`, `wf_opt_store_names`, `wf_opt_wide_class_cold`
- c_wavefront_opt.c, used by b1 in opt b1-test: `wf_opt_intern_type`, `wf_opt_type_from_wftype`
- c_wavefront_opt.c, used by codegen opt in opt b1-test: `wf_opt_check_fallback_compat`, `wf_opt_lower_base_cold`
- c_wavefront_opt.c, used by pp in opt b1-test: `wf_opt_pragma_stdc_code_cold`, `wf_opt_seed_predefs_cold`
- c_wavefront_opt.c, used by unit in opt b1-test: `wf_opt_begin_unit_cold`, `wf_opt_reset_unit_cold`
- c_wavefront_opt.c, used by entry in opt: `wf_opt_init_cold`
- c_wavefront_opt.c, used by lower b1 codegen opt in opt b1-test: `wf_opt_names_for`

### capture: inline functions

- c_wavefront_opt.c, used by b1 in opt b1-test: `wf_opt_make_array`, `wf_opt_make_prim`
- c_wavefront_opt.c, used by intern lower in opt b1-test: `wf_opt_bind_changes`, `wf_opt_name_changes`
- c_wavefront_opt.c, used by lower in opt b1-test: `wf_opt_is_atomic_tok`, `wf_opt_struct_completes`
- c_wavefront_opt.c, used by lower b1 in opt b1-test: `wf_opt_changes_later`, `wf_opt_struct_is_late`
- c_wavefront_opt.c, used by intern in opt b1-test: `wf_opt_proto_changes`
- c_wavefront_opt.c, used by lower unit in opt b1-test: `wf_opt_should_capture`

### capture: fields

- c_wavefront_opt.h, used by opt in opt b1-test: `WfOptCtx.attr_count`, `WfOptCtx.slab_raw`, `WfOptCtx.slab_raw_bytes`, `WfOptCtx.stats`,
  `WfOptCtx.str_used`, `WfOptCtx.sym_seen_cap`, `WfOptCtx.sym_seen_cur`, `WfOptCtx.sym_seen_gen`, `WfOptCtx.unit_finished`,
  `WfOptFnDesc.fallback_ref_count`, `WfOptFnDesc.fallback_ref_off`, `WfOptUnitStore.fallback_ref_cap`, `WfOptUnitStore.fallback_ref_used`,
  `WfOptUnitStore.fallback_refs`, `WfOptUnitStore.line_span_used`, `WfOptUnitStore.name_count`, `WfOptUnitStore.name_max`, `WfOptUnitStore.name_sid`
- c_wavefront_opt.h, used by b1 in opt b1-test: `WfOptCtx.field_meta`, `WfOptCtx.field_meta_cap`, `WfOptCtx.fn_sig_params`, `WfOptCtx.fn_sigs`,
  `WfOptCtx.ident_meta`, `WfOptCtx.ident_meta_cap`, `WfOptCtx.struct_from`, `WfOptCtx.struct_meta`, `WfOptCtx.struct_meta_cap`, `WfOptCtx.types`,
  `WfOptFnDesc.attr_flags`, `WfOptFnDesc.fenv_access`, `WfOptFnDesc.fp_contract`, `WfOptUnitStore.param_opt_tys`, `WfOptUnitStore.tok_huge`,
  `WfOptUnitStore.weak_in_body`
- c_wavefront_opt.h, used by lower b1 in opt b1-test: `WfOptCtx.id_atomic`, `WfOptFnDesc.data_off`, `WfOptFnDesc.nparams`, `WfOptFnDesc.param_off`,
  `WfOptFnDesc.pragma_pack`, `WfOptFnDesc.tok_off`, `WfOptUnitStore.param_ids`, `WfOptUnitStore.param_wf_tys`, `WfOptUnitStore.tok_kind`
- c_wavefront_opt.h, used by b1 opt in opt b1-test: `WfOptCtx.fn_sig_count`, `WfOptCtx.fn_sig_param_used`, `WfOptCtx.type_count`,
  `WfOptFnDesc.fn_index`, `WfOptUnitStore.param_used`, `WfOptUnitStore.tok_cap`, `WfOptUnitStore.tok_data_used`, `WfOptUnitStore.tok_owned`
- c_wavefront_opt.h, used by lower b1 codegen in opt b1-test: `WfOptCtx.b1_lacks`, `WfOptFnDesc.wf_fn_flags`, `WfOptFnDesc.wf_ret_ty`
- c_wavefront_opt.h, used by lower b1 codegen opt opt_cli in opt b1-test: `WfOptCtx.store`, `WfOptFnDesc.flags`, `WfOptUnitStore.fns`
- c_wavefront_opt.h, used by b1 codegen in opt b1-test: `WfOptUnitStore.always_inline`, `WfOptUnitStore.tok_longest`
- c_wavefront_opt.h, used by lower b1 codegen opt in opt b1-test: `WfOptFnDesc.name_id`, `WfOptFnDesc.tok_count`
- c_wavefront_opt.h, used by b1 codegen opt in opt b1-test: `WfOptUnitStore.tok_kind_used`
- c_wavefront_opt.h, used by codegen opt in opt b1-test: `WfOptCtx.fallback_diag`
- c_wavefront_opt.h, used by lower in opt b1-test: `WfOptCtx.cur_decl_start`
- c_wavefront_opt.h, used by lower b1 opt in opt b1-test: `WfOptUnitStore.tok_data`
- c_wavefront_opt.h, used by lower b1 opt opt_cli in opt b1-test: `WfOptUnitStore.fn_count`
- c_wavefront_opt.h, used by opt entry in opt b1-test: `WfOptCtx.capture_active`
- c_wavefront_opt.h, used by opt entry in opt: `WfOptCtx.fell_back`

## b1

34 functions, 2 inline functions, 5 types, 42 fields, 5 enumerators, 3 macros.

### b1: functions

- c_wavefront_opt_b1_c17.c, used by lower in opt b1-test: `wf_b1d_ensure_structured`
- c_wavefront_opt_b1_common.c, used by codegen in opt: `wf_b1_import_unit_globals`, `wf_b1_mod_ctx_destroy`, `wf_b1_mod_ctx_init`,
  `wf_opt_mod_reuse_for_engine`
- c_wavefront_opt_b1_common.c, used by lower in opt b1-test: `wf_b1_emit_member`, `wf_b1_store_to_lval`
- c_wavefront_opt_b1_sink.c, used by lower in opt b1-test: `wf_sink_close_brace`, `wf_sink_close_single`, `wf_sink_end_no_return`,
  `wf_sink_ensure_open_bb`, `wf_sink_eval_binop_or_assign`, `wf_sink_eval_direct_call`, `wf_sink_eval_ident`, `wf_sink_eval_lparen_type`,
  `wf_sink_eval_postfix_slow`, `wf_sink_eval_rare_atom`, `wf_sink_eval_unary_or_cast`, `wf_sink_handle_label`, `wf_sink_handle_return`,
  `wf_sink_is_decl_ident`, `wf_sink_local_decl`, `wf_sink_push_block_ctrl`, `wf_sink_refuse_cap`, `wf_sink_sc_push`, `wf_sink_sc_reduce`,
  `wf_sink_start_if_while`, `wf_sink_stmt_other`, `wf_sink_try_fast_assign`
- c_wavefront_opt_b1_sink.c, used by codegen in opt: `wf_b1_sink_lower_fn`
- c_wavefront_opt_inline.c, used by codegen in opt: `wf_inl_begin`, `wf_inl_lower`, `wf_inl_prepare`, `wf_inl_returns_twice`

### b1: inline functions

- c_wavefront_opt_b1_common.c, used by codegen in opt: `wf_b1_drop_rows`
- c_wavefront_opt_b1_sink_hdr.h, used by lower in opt b1-test: `wf_sink_stmt_value`

### b1: types

- c_wavefront_opt_b1_common.c, used by codegen in opt: `WfB1ModuleCtx`
- c_wavefront_opt_b1_common.c, used by lower in opt b1-test: `WfB1FnCtx`
- c_wavefront_opt_b1_sink_hdr.h, used by lower in opt b1-test: `WfB1LocFast`, `WfB1SinkCtx`, `WfB1Val`

### b1: fields

- c_wavefront_opt.h, used by lower in opt b1-test: `WfOptCtx.b1_sink`
- c_wavefront_opt_b1_common.c, used by codegen in opt: `WfB1ModuleCtx.has_thread_locals`, `WfB1ModuleCtx.ident_cap`, `WfB1ModuleCtx.ident_fn_cache`,
  `WfB1ModuleCtx.inl`, `WfB1ModuleCtx.last_refusal`, `WfB1ModuleCtx.last_refused`, `WfB1ModuleCtx.last_unread`, `WfB1ModuleCtx.objsym_cap`,
  `WfB1ModuleCtx.objsym_to_sym`, `WfB1ModuleCtx.referred`, `WfB1ModuleCtx.referred_cap`, `WfB1ModuleCtx.roomy`, `WfB1ModuleCtx.sym_bss_anon`,
  `WfB1ModuleCtx.sym_data_anon`, `WfB1ModuleCtx.sym_rodata`, `WfInlFn.func`, `WfInlFn.state`, `WfInline.arena`, `WfInline.fns`, `WfInline.last`
- c_wavefront_opt_b1_sink_hdr.h, used by lower in opt b1-test: `WfB1LocFast.aux`, `WfB1LocFast.meta_fast`, `WfB1LocFast.var_id`, `WfB1LocFast.wf_ty`,
  `WfB1SinkCtx.cast_oty`, `WfB1SinkCtx.cast_top`, `WfB1SinkCtx.cast_wty`, `WfB1SinkCtx.cur_term_ptr`, `WfB1SinkCtx.expr_depth`,
  `WfB1SinkCtx.expr_next_p`, `WfB1SinkCtx.fc_ptr`, `WfB1SinkCtx.loc_fast`, `WfB1SinkCtx.pre_vtop`, `WfB1SinkCtx.refused_ptr`,
  `WfB1SinkCtx.stmt_ctrl_base`, `WfB1SinkCtx.stmt_depth`, `WfB1SinkCtx.stmt_last_val`, `WfB1SinkCtx.vstk`, `WfB1SinkCtx.vstk_sb`,
  `WfB1SinkCtx.vstk_vsp`, `WfB1Val.meta`

### b1: enumerators

- c_wavefront_opt_b1_common.c, used by codegen in opt: `WF_B1_REFUSE_CAP_EXCEEDED`, `WF_INL_OPEN`, `WF_INL_TAKEN`
- c_wavefront_opt_b1_sink_hdr.h, used by lower in opt b1-test: `WF_B1_V_IMM_I`, `WF_B1_V_NONE`

### b1: macros

- c_wavefront_opt_b1_sink_hdr.h, used by lower in opt b1-test: `BUSTER_WF_B1_LOC_ANY_MASK`, `BUSTER_WF_B1_LOC_BIND_MASK`, `BUSTER_WF_B1_LOC_TYPEDEF`

## b2

1 function, 6 inline functions, 2 types, 4 fields, 1 enumerator, 3 macros, 1 table.

### b2: functions

- c_wavefront_opt_b2_soa.c, used by codegen in opt: `wf_b2_soa_run_func`

### b2: inline functions

- c_wavefront_opt_b2.h, used by codegen in opt: `wf_b2_soa_build_func`, `wf_b2_work_destroy`, `wf_b2_work_init_ex`
- c_wavefront_opt_b2.h, used by emit in opt b2-test: `wf_b2_fcmp_to_x86_cc`, `wf_b2_icmp_swap`, `wf_b2_icmp_to_x86_cc`

### b2: types

- c_wavefront_opt_b2.h, used by codegen in opt: `WfOptB2Work`, `WfOptSoAFunc`

### b2: fields

- c_wavefront_opt_b2.h, used by codegen in opt: `WfOptB2Work.arena`, `WfOptB2Work.isa`, `WfOptB2Work.syms`, `WfOptB2Work.unshared_slots`

### b2: enumerators

- c_wavefront_opt_b2.h, used by codegen in opt: `WF_B2_K_ALL`

### b2: macros

- c_wavefront_opt_b2.h, used by codegen in opt: `BUSTER_WF_B2_ISA_BMI1`
- c_wavefront_opt_b2.h, used by emit codegen in opt b2-test: `BUSTER_WF_B2_ISA_BMI2`
- c_wavefront_opt_b2_soa.c, used by emit in opt b2-test: `BUSTER_B2_OUTLINE`

### b2: tables

- c_wavefront_opt_b2.h, used by emit in opt b2-test: `wf_b2_sysv_gpr_args`

## enc

2 functions, 4 types, 19 fields, 19 enumerators, 1 macro.

### enc: functions

- c_wavefront_opt_enc.c, used by codegen in opt: `wf_opt_enc_job`, `wf_opt_enc_work_init`

### enc: types

- c_wavefront_opt_enc.h, used by codegen in opt: `WfOptEncJob`, `WfOptEncReloc`, `WfOptEncResult`, `WfOptEncWork`

### enc: fields

- c_wavefront_opt_enc.h, used by codegen in opt: `WfOptEncJob.isa`, `WfOptEncJob.label_count`, `WfOptEncJob.label_off`, `WfOptEncJob.label_op`,
  `WfOptEncJob.op_count`, `WfOptEncJob.ops`, `WfOptEncJob.out`, `WfOptEncJob.out_cap`, `WfOptEncJob.reloc_cap`, `WfOptEncJob.relocs`,
  `WfOptEncJob.text_base`, `WfOptEncReloc.addend`, `WfOptEncReloc.offset`, `WfOptEncReloc.sym_idx`, `WfOptEncReloc.type`, `WfOptEncResult.bytes`,
  `WfOptEncResult.fail_op`, `WfOptEncResult.reloc_count`, `WfOptEncResult.status`

### enc: enumerators

- c_wavefront_opt_enc.h, used by emit in opt b2-test: `WF_MACH_ADC_RI`, `WF_MACH_ADC_RR`, `WF_MACH_CQO`, `WF_MACH_DIV`, `WF_MACH_IDIV`,
  `WF_MACH_LEAVE`, `WF_MACH_LEA_LABEL`, `WF_MACH_MUL`, `WF_MACH_POP`, `WF_MACH_PUSH`, `WF_MACH_RAW`, `WF_MACH_SAR_CL`, `WF_MACH_SBB_RR`,
  `WF_MACH_SHL_CL`, `WF_MACH_SHR_CL`, `WF_MACH_XORPS`, `WF_MACH_XORPS_ZERO`, `WF_MACH_XOR_ZERO`
- c_wavefront_opt_enc.h, used by codegen in opt: `WF_ENC_OK`

### enc: macros

- c_wavefront_opt_enc.h, used by emit in opt b2-test: `BUSTER_WF_ENC_F_MEM_TPOFF`

## emit

2 functions, 1 type, 7 fields, 1 enumerator, 3 macros.

### emit: functions

- c_wavefront_opt_emit.c, used by codegen in opt: `wf_opt_emit_func`, `wf_opt_emit_tables`

### emit: types

- c_wavefront_opt_emit.h, used by codegen in opt: `WfOptEmitOut`

### emit: fields

- c_wavefront_opt_emit.h, used by codegen in opt: `WfOptEmitOut.const_count`, `WfOptEmitOut.consts`, `WfOptEmitOut.label_count`,
  `WfOptEmitOut.label_op`, `WfOptEmitOut.op_count`, `WfOptEmitOut.ops`, `WfOptEmitOut.refused`

### emit: enumerators

- c_wavefront_opt_emit.h, used by codegen in opt: `WF_EMIT_FN_COUNT`

### emit: macros

- c_wavefront_opt_emit.h, used by codegen in opt: `BUSTER_WF_EMIT_SYM_CONSTS`, `BUSTER_WF_EMIT_SYM_GOTTPOFF`, `BUSTER_WF_EMIT_SYM_HELPER`

## codegen

8 functions, 1 field, 1 macro, 1 table.

### codegen: functions

- c_wavefront_opt_codegen.c, used by opt in opt: `wf_opt_codegen_check_left`, `wf_opt_codegen_destroy`, `wf_opt_codegen_end`,
  `wf_opt_codegen_is_left`, `wf_opt_codegen_try`, `wf_opt_codegen_waits`
- c_wavefront_opt_codegen.c, used by capture in opt: `wf_opt_forget_function_cold`
- c_wavefront_opt_codegen.c, used by lower in opt: `wf_opt_note_reference_cold`

### codegen: fields

- c_wavefront_opt.h, used by lower in opt b1-test: `WfOptCtx.checking`

### codegen: macros

- c_wavefront_opt_codegen.c, used by opt_cli in opt: `BUSTER_WF_OPT_VERIFY_RULES`

### codegen: tables

- c_wavefront_opt.c, used by opt in opt: `wf_opt_cg`

## opt

4 functions.

### opt: functions

- c_wavefront_opt.c, used by entry in opt: `wf_opt_list_functions_cold`, `wf_opt_report_stats_cold`
- c_wavefront_opt.c, used by unit in opt b1-test: `wf_opt_destroy_cold`, `wf_opt_finish_unit_cold`

## cxx_text

16 functions, 5 inline functions, 10 fields, 1 table.

### cxx_text: functions

- cxx_macros.c, used by pp in cxx: `cxx_answer`, `cxx_dynamic_macro`, `cxx_if_line_value`, `cxx_if_number`, `cxx_library_dirs`, `cxx_seed_queries`,
  `cxx_spell_for_string`, `cxx_text_if_word`
- cxx_macros.c, used by unit in cxx: `cxx_push_command_text`, `cxx_seed_words`
- cxx_macros.c, used by entry in cxx: `cxx_set_dialect`
- cxx_source.c, used by cxx_print in cxx: `cxx_raw_spelling`
- cxx_source.c, used by pp in cxx: `cxx_pasted_text`
- cxx_source.c, used by pp cxx_print in cxx: `cxx_number_restore`
- cxx_source.c, used by pp unit in cxx: `cxx_normalise`
- cxx_source.c, used by scan pp cxx_index in cxx: `cxx_literal_suffix`

### cxx_text: inline functions

- cxx.h, used by pp lex in cxx: `cxx_lt_stands_alone`
- cxx_macros.c, used by pp in cxx: `cxx_if_kind`, `cxx_is_if_word`, `cxx_is_query`, `cxx_word_is_macro`

### cxx_text: fields

- cxx.h, used by intern pp lex in cxx: `CxxRun.token`, `CxxUnit.run_count`, `CxxUnit.runs`
- cxx.h, used by intern in cxx: `CxxUnit.kind_of_word`, `CxxUnit.long_name_count`
- cxx.h, used by intern unit in cxx: `CxxUnit.long_name_mask`
- cxx.h, used by pp lex in cxx: `CxxRun.place`
- cxx.h, used by scan cxx_tape in cxx: `CxxUnit.dialect`
- cxx_macros.c, used by cli in cxx: `CxxDialectName.dialect`, `CxxDialectName.name`

### cxx_text: tables

- cxx_macros.c, used by cli in cxx: `cxx_dialect_names`

## cxx_names

2 functions, 6 fields.

### cxx_names: functions

- cxx_names.c, used by cxx_index in cxx: `cxx_enter_names`, `cxx_take`

### cxx_names: fields

- cxx.h, used by cxx_tape cxx_index in cxx: `CxxSpan.end`, `CxxSpan.fresh`, `CxxSpan.next`, `CxxUnit.spans`
- cxx.h, used by cxx_index cxx_print in cxx: `CxxUnit.decl_count`, `CxxUnit.decls`

## cxx_tape

2 functions, 4 fields.

### cxx_tape: functions

- cxx_tape.c, used by unit in cxx: `cxx_end_tape`, `cxx_take_tile`

### cxx_tape: fields

- cxx.h, used by cxx_index cxx_print in cxx: `CxxTape.data`, `CxxTape.kinds`
- cxx.h, used by cxx_index cxx_print entry in cxx: `CxxTape.count`, `CxxUnit.tape`

## cxx_index

1 function, 3 fields.

### cxx_index: functions

- cxx_index.c, used by entry in cxx: `cxx_index_unit`

### cxx_index: fields

- cxx.h, used by cxx_print in cxx: `CxxUnit.index_refused_at`, `CxxUnit.scopes`
- cxx.h, used by cxx_print entry in cxx: `CxxUnit.index_refused`

## cxx_print

2 functions.

### cxx_print: functions

- tools/wavefront/wf_cxx_print.c, used by entry in cxx: `cxx_print_declarations`, `cxx_print_tokens`

## cli

13 functions, 2 types, 11 fields, 1 macro, 1 table.

### cli: functions

- tools/wavefront/wf_cli.c, used by entry in cc opt cxx: `wf_cli_apply`, `wf_cli_check`, `wf_cli_take`
- tools/wavefront/wf_cli.c, used by entry in cc opt: `wf_cli_remove_failed_unit`, `wf_cli_write_depfile`
- tools/wavefront/wf_cli.c, used by opt_cli in opt b1-test: `wf_cli_error`, `wf_cli_starts_with`
- tools/wavefront/wf_cli.c, used by entry in cc: `wf_cli_in_list`
- tools/wavefront/wf_cli.c, used by opt_cli in opt: `wf_cli_dep_path`
- tools/wavefront/wf_cli.c, used by opt_cli entry in cc opt: `wf_cli_remove_failed_input`
- tools/wavefront/wf_manifest.c, used by entry in cc: `wf_manifest_destroy`, `wf_manifest_load`, `wf_manifest_run`

### cli: types

- tools/wavefront/wf_cli.c, used by entry in cc opt cxx: `WfCli`
- tools/wavefront/wf_manifest.c, used by entry in cc: `WfManifest`

### cli: fields

- tools/wavefront/wf_cli.c, used by opt_cli entry in cc opt: `WfCli.dep_write`, `WfCli.include_count`, `WfCli.out_path`
- tools/wavefront/wf_cli.c, used by entry in cc opt cxx: `WfCli.manifest_path`, `WfCli.tool`
- tools/wavefront/wf_cli.c, used by opt_cli entry in cc opt cxx: `WfCli.in_count`, `WfCli.in_files`
- tools/wavefront/wf_cli.c, used by entry in cxx: `WfCli.dialect`
- tools/wavefront/wf_cli.c, used by opt_cli in opt: `WfCli.includes`
- tools/wavefront/wf_manifest.c, used by entry in cc: `WfManifest.any_dep`, `WfManifest.job_count`

### cli: macros

- tools/wavefront/wf_cli.c, used by opt_cli in opt: `BUSTER_WF_CLI_PATH_MAX`

### cli: tables

- tools/wavefront/wf_cli.c, used by entry in cc: `wf_cli_operand_rejected`

## opt_cli

5 functions.

### opt_cli: functions

- tools/wavefront/wf_opt_cli.c, used by entry in opt: `wf_opt_cli_take`
- tools/wavefront/wf_opt_record.c, used by entry in opt: `wf_opt_default_object`, `wf_opt_record_fell_back`, `wf_opt_record_open`,
  `wf_opt_record_unit`
