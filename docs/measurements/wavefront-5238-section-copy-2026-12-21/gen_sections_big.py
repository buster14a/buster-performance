#!/usr/bin/env python3
# Generate sections_big.h for the large-section writev fixture: 4 MiB .rodata string, 64 KiB .data and 64 KiB .tdata.
n = 4 * 1024 * 1024
chunk = "0123456789abcdef" * 4
with open("sections_big.h", "w") as f:
    f.write("__thread unsigned char wf_big_tdata[64u << 10] = { 5, 6, 7, 8 };\n")
    f.write("unsigned char wf_big_data[64u << 10] = { 9, 10, 11, 12 };\n")
    f.write('const char* wf_big_str = "')
    for _ in range(n // len(chunk)):
        f.write(chunk)
    f.write('";\n')
    f.write("int wf_big_fn(void) { return wf_big_str[0] + wf_big_tdata[1] + wf_big_data[2]; }\n")
with open("sections_big.c", "w") as f:
    f.write('#include "sections_big.h"\n')
