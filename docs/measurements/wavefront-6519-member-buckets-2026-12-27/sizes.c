// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include <buster/compiler/c_wavefront_base.h>
#include <stdio.h>
int main(void)
{
    printf("eng %zu, space %zu, members %zu\n", sizeof(WfEngine), (2ul << 20) - sizeof(WfEngine) - 0xe00, sizeof(WfMemberSet));
}
