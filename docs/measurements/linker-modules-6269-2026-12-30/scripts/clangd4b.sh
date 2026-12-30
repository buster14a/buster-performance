#!/bin/bash
S=/tmp/claude-0/s/807251852245/scratchpad; cd /home/user/wt-mod4b; rm -f $S/m4a/clangd.bad
xargs -a $S/m4a/clangd.list -P 3 -I{} sh -c 'clangd --check={} --check-lines=1-1 --compile-commands-dir=build > /tmp/claude-0/s/807251852245/scratchpad/m4a/clangd-$(echo {} | tr / _).log 2>&1 || echo {} >> /tmp/claude-0/s/807251852245/scratchpad/m4a/clangd.bad'
echo "clangd: $(wc -l < $S/m4a/clangd.list) files, $(cat $S/m4a/clangd.bad 2>/dev/null | wc -l) with errors"
