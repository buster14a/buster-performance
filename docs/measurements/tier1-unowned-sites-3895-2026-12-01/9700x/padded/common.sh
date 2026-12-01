W=$HOME/buster-fast-bench/3895-claude-padded
export EXCLUSIVE_OWNER=claude-3895 EXCLUSIVE_TITLE="Tier 1: unowned edge traffic and spills in Lua (#3895)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3895
L=$HOME/buster-fast-bench/exclusive.sh
I=$W/inputs
REVS=${REVS:-base ampx ampg ampr amppf rmm rmp rmr rmf}
export CHUNKS=${CHUNKS:-5}
