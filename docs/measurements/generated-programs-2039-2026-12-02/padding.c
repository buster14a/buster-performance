// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Retained executable bytes between input sections. The program never calls this function.
void program_padding(void)
{
    __asm__ volatile(".rept 173\n\tnop\n\t.endr");
}
