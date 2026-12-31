// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Keep the byte in .data in every case.
#include <stdint.h>
volatile uint32_t wf_experiment_mask = 16u + REQUEST;
