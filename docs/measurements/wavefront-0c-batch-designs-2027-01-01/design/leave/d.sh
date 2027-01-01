. ~/wf-exp/design/w/args.sh
for c in raddbg lnk; do args_for $c /dev/null; n=${#ARGS[@]}; clang -M -MF d.$c.d -ferror-limit=0 "${ARGS[@]:1:$((n-3))}" 2>d.$c.err; done
