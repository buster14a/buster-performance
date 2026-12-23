#!/bin/sh
# tailscale ssh HOST COMMAND, here instead of there
cd "$FAKE_HOME" && exec env HOME="$FAKE_HOME" sh -c "$3"
