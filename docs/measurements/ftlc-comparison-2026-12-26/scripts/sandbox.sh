#!/bin/bash
# sandbox.sh KIT COMMAND...: runs COMMAND in KIT without a network, and with nothing of the home folder but KIT. ftlc is a
# third-party program (built here from its published source), and so are the programs it builds.
k=$(realpath "$1")
shift
exec unshare -rmn --propagation private /bin/bash -c '
    k=$1
    shift
    m=/dev/shm/ftlc-kit-mount.$$
    mkdir "$m" && mount --bind "$k" "$m" && mount -t tmpfs tmpfs /home && mkdir -p "$k" && mount --bind "$m" "$k" || exit 99
    umount "$m" && rmdir "$m"
    cd "$k" && exec "$@"' _ "$k" "$@"
