// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
//
// test-tape alone: c_tape.c's unit and its tests, for builds of other targets and sanitizers than the product's.
#include "buster/compiler/c_tape.c"

int main(int argc, char** argv)
{
    return run_c_tape_tests(argc, argv);
}
