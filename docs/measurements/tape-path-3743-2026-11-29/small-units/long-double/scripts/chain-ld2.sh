#!/bin/bash
# chain-ld2.sh: after chain-ld.sh: main at ec87a4b3f from a clean tree, its product numbers; a hold a step.
cd ~/buster-fast-bench/3743-claude
until [ -f chain-ld.done ]; do sleep 10; done
./lock.sh "build main ec87a4b3f, clean" bash -c 'cd tree-main && git checkout -q -- . && git clean -fdq src && cd .. && ./tree.sh ec87a4b3f' > tree-ec87a4b3f.log 2>&1
./lock.sh "product, main ec87a4b3f" ./prod.sh tree-main > prod-ec87a4b3f.log 2>&1
echo done > chain-ld2.done
