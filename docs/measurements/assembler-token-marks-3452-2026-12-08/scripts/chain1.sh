#!/bin/bash
# chain1.sh: the setup at main, then main's compiler (am).
cd ~/buster-fast-bench/3452-claude-epic || exit 1
./setup.sh 251d76b91 && [ "$(cat setup.status)" = ok ] && ./mk.sh am tree-a
echo done > chain1.status
