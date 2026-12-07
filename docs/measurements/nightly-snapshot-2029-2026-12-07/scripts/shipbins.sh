#!/bin/bash
# Copy each new compiler-REV to benchpress's bin/ (zstd over ssh), checking its SHA-256, until the builds finish.
cd /tmp/claude-0/s/747789512390/scratchpad/bisect-bin || exit 1
touch shipped.txt
while true; do
    done_builds=$(grep -c finished-builds ../builds3.txt)
    for f in compiler-*; do
        grep -qx "$f" shipped.txt && continue
        local_sum=$(sha256sum "$f" | cut -c1-16)
        remote_sum=$(zstd -q -3 -c "$f" | timeout 600 tailscale ssh david@benchpress "cd ~/buster-fast-bench/2029-claude && zstd -q -d -c > bin/$f.part && chmod +x bin/$f.part && mv bin/$f.part bin/$f && sha256sum bin/$f | cut -c1-16")
        if [ "$local_sum" = "$remote_sum" ]; then echo "$f" >> shipped.txt; echo "shipped $f $local_sum"; else echo "ship-failed $f"; fi
    done
    [ "$done_builds" -gt 0 ] && break
    sleep 30
done
echo finished-shipping
