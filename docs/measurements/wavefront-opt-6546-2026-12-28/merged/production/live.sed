# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Apply to ../compare.c. Leave stdout connected to the byte comparator.
s/posix_spawn_file_actions_addopen(\&actions, 1, log/posix_spawn_file_actions_addopen(\&actions, 2, log/
s/posix_spawn_file_actions_adddup2(\&actions, 1, 2) == 0 \&\& //
/printf("%s-%04u\\t%s\\n"/c\
            if (printf("U %s-%04u\\n", corpus.kind->label, u) < 0 || fflush(stdout) != 0) exit(2);
