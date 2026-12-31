// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Diagnostic build only. One translation unit per process, so these arrays start clear.
static unsigned char reach_kind[524288];
static unsigned char reach_typed[524288];
static unsigned char reach_definition[524288];
static unsigned char reach_pending[65536];
static unsigned char reach_lazy[524288];
static unsigned reach_count;
static unsigned reach_lists;
static unsigned reach_records;
static unsigned reach_read[65536];
static unsigned reach_full[524288];
static unsigned reach_result[524288];
