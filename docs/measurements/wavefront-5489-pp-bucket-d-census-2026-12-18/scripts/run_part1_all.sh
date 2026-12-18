#!/usr/bin/env bash
set -euo pipefail
S="$HOME/buster-fast-bench/census-5489-pp-bucket-d/scripts"
chmod +x "$S"/*.sh "$S/parse_cg.py"
"$S/run_part1_stats_stages.sh"
"$S/run_part1_flat_and_cg.sh"
"$S/run_part1_ibs_lbr.sh"
echo "PART1_MASTER_DONE $(date -u +%Y-%m-%dT%H:%M:%SZ)"
