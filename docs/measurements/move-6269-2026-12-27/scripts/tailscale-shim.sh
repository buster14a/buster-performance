#!/bin/bash
# the tools' own `send` packs, uploads and checks; only the start of their own loop is left out, since line.sh takes the turns for all of them
args=("$@"); last=$((${#args[@]} - 1))
args[$last]=$(printf '%s' "${args[$last]}" | sed -E 's#\{ setsid nohup \./wf_bench --[a-z-]+ run \. > run\.log 2>&1 < /dev/null & \}#touch waits-for-line#; s#started in#uploaded to#')
exec /usr/bin/env PATH="${PATH#*/shim:}" tailscale "${args[@]}"
