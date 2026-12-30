#!/usr/bin/env bash
# kfault.sh OUT ARM ROW: what one process's time in the kernel goes to, by system call and by fault, from ftrace's function graph (needs sudo). For a picture, not for times
D=/dev/shm/claude-wf0c-next; ls -la /sys/kernel/tracing 2>&1 | head -2; sudo -n ls /sys/kernel/tracing | head -50 | tr '\n' ' '; sudo -n cat /sys/kernel/tracing/available_tracers
