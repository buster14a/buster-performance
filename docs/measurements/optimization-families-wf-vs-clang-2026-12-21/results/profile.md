# Cycle samples by kind of instruction, switch chains and functions

## speedtest1

| kind | wf | clang-O0 | 0.0 | clang-O2 |
| --- | ---: | ---: | ---: | ---: |
| samples | 14186 | 14189 | 11911 | 6343 |
| chains of 4 or more cases in the executable | 76 | 0 | 0 | 0 |
| switch chain | 10.8% | 0.0% | 0.0% | 0.0% |
| frame store | 9.4% | 13.8% | 15.0% | 2.4% |
| frame load | 12.2% | 22.9% | 24.4% | 5.0% |
| push/pop | 3.7% | 3.9% | 0.4% | 5.0% |
| call/ret/leave | 4.5% | 3.1% | 4.4% | 1.8% |
| branch | 4.6% | 9.9% | 8.9% | 16.0% |
| other load | 7.6% | 10.1% | 9.7% | 13.5% |
| other store | 2.4% | 3.9% | 5.6% | 5.7% |
| lea | 2.3% | 0.6% | 0.8% | 3.9% |
| register only | 35.4% | 24.3% | 22.2% | 33.0% |
| outside the executable (libc, kernel entry) | 7.1% | 7.5% | 8.5% | 13.7% |

wf, top functions: sqlite3VdbeExec 16.5%, yy_reduce 5.5%, sqlite3RunParser 4.6%, sqlite3BtreeIndexMoveto 1.9%, jsonTranslateTextToBlob 1.5%, yy_find_reduce_action 1.4%, vdbeRecordCompareInt 1.2%, yy_find_shift_action 1.2%

wf, switch chains by function: sqlite3VdbeExec 6.77%, yy_reduce 3.19%, sqlite3GetToken 0.23%, sqlite3VdbeSerialGet 0.16%, jsonTranslateTextToBlob 0.07%, sqlite3_str_vappendf 0.06%

clang-O0, top functions: sqlite3VdbeExec 10.0%, yy_shift 2.8%, yy_find_shift_action 2.6%, yy_reduce 2.0%, yy_find_reduce_action 1.9%, sqlite3Parser 1.9%, vdbeRecordCompareInt 1.6%, sqlite3BtreeIndexMoveto 1.6%

0.0, top functions: sqlite3VdbeExec 11.9%, yy_shift 4.0%, yy_find_shift_action 2.8%, sqlite3Parser 2.0%, yy_find_reduce_action 1.8%, sqlite3BtreeIndexMoveto 1.7%, yy_reduce 1.6%, vdbeRecordCompareInt 1.5%

clang-O2, top functions: sqlite3VdbeExec 14.0%, sqlite3RunParser 4.5%, yy_reduce 3.3%, sqlite3BtreeIndexMoveto 2.8%, sqlite3ExprAssignVarNumber 2.2%, sqlite3_str_vappendf 1.9%, resolveExprStep 1.7%, jsonTranslateTextToBlob 1.6%

## radbin

| kind | wf | clang-O0 | 0.0 | clang-O2 |
| --- | ---: | ---: | ---: | ---: |
| samples | 35702 | 31535 | 24715 | 8227 |
| chains of 4 or more cases in the executable | 98 | 0 | 0 | 0 |
| switch chain | 0.2% | 0.0% | 0.0% | 0.0% |
| frame store | 26.8% | 28.8% | 37.0% | 55.0% |
| frame load | 19.3% | 38.5% | 17.5% | 6.3% |
| push/pop | 20.0% | 3.3% | 0.0% | 0.6% |
| call/ret/leave | 5.3% | 1.8% | 1.7% | 0.1% |
| branch | 2.6% | 3.5% | 5.1% | 6.7% |
| other load | 2.6% | 2.7% | 10.4% | 9.8% |
| other store | 1.1% | 1.2% | 6.6% | 1.5% |
| lea | 0.3% | 0.2% | 0.2% | 0.4% |
| register only | 20.6% | 8.1% | 9.7% | 17.6% |
| outside the executable (libc, kernel entry) | 1.1% | 11.9% | 11.8% | 2.0% |

wf, top functions: dw2_read_form_val 23.1%, dw2_read_tag 14.5%, d2r_convert 12.4%, str8_deserial_read_uleb128 9.6%, str8_deserial_read 8.0%, _mm512_setzero_si512 4.4%, XXH3_len_4to8_64b 2.6%, u64_hash_from_seed_str8 2.3%

wf, switch chains by function: d2r_convert 0.12%, dw_info_from_expr_op 0.05%, indented_from_string 0.02%

clang-O0, top functions: dw2_read_tag 28.7%, d2r_convert 17.8%, dw2_read_form_val 10.9%, XXH3_rrmxmx 2.8%, XXH3_len_4to8_64b 2.5%, str8_deserial_read_uleb128 2.4%, str8_deserial_read 2.1%, contains_1u64 1.6%

0.0, top functions: dw2_read_form_val 26.3%, dw2_read_tag 18.5%, d2r_convert 8.4%, XXH_INLINE_XXH3_64bits_withSeed 7.4%, str8_deserial_read_uleb128 6.1%, str8_deserial_read 5.0%, XXH3_rrmxmx 1.8%, rdi_hash 1.6%

clang-O2, top functions: dw2_read_form_val 61.9%, d2r_convert 13.8%, dw2_read_tag 12.5%, rdim_bake 4.7%, u64_hash_from_seed_str8 2.8%, rdim_bake_string_map_loose_insert 1.2%, arena_push 0.6%, raddbg_vsprintfcb 0.1%

