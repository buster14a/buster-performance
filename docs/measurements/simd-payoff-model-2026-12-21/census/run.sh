#!/bin/sh
# Rebuild the census: from a buster checkout at da64b94016eb with hooks.diff applied, and the pinned corpus
# (tools/ci/fetch-corpus.sh), then summarize the streams. Runs in a cloud container: counts are input statistics.
#   clang -O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -DWF_RUNS_CENSUS -Isrc \
#       tools/wavefront/wf_driver.c wf_runs_dump.c -o buster-wf-census -lm
#   WF_RUNS_PREFIX=$PWD/sqlite3 ./buster-wf-census -c corpus/sqlite/sqlite3.c -Icorpus/sqlite -o /dev/shm/sqlite3.o
# Stream 0 = tokens a 64-byte lexer block, 1 = labels a 16-mop encoder chunk, 2 = branch patches a chunk.
set -eu
here=$(cd -- "$(dirname -- "$0")" && pwd)
for unit in sqlite3 shell; do
    python3 "$here/../runs.py" "$here/$unit.lex_block_tokens.bin" 8 12 16 20 24 32
    python3 "$here/../runs.py" "$here/$unit.enc_chunk_labels.bin" 0 1 2 4
    python3 "$here/../runs.py" "$here/$unit.enc_chunk_branches.bin" 0 1 2 4
done
