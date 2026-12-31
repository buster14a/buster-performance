# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Use with expanded.sed. Apply to the optimizer driver only.
/const char\* const dst_o = out_path != NULL ? out_path : wf_opt_default_object/i\
                    fprintf(stderr, "source %u %s\\n", fi, in_files[fi]);
