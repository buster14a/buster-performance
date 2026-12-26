#!/usr/bin/env bash
# Detached ordered queue script on benchpress (one short <=110s exclusive.sh hold per step!)
# Per llm-memory/projects/buster-fast/benchpress-one-user-at-a-time.md:
# runs via setsid -f so local SSH timeouts never kill or orphan waiters, and releases the 9700X lock between every hold.
set -uo pipefail

WORK="$HOME/buster-fast-bench/arch10x-agy"
LOG="$WORK/queue.log"
STATUS="$WORK/QUEUE_STATUS.txt"
LINK="v1/default/jetski_remote_agents_3p_devbox/cb9c0431-df7f-4645-9c47-ce41f2c50c4d"

log() { echo "[$(date -u +%Y-%m-%dT%H:%M:%SZ)] $*" | tee -a "$LOG" >> "$STATUS"; }

: > "$STATUS"
log "QUEUE_START pid=$$"

# Step 0: wait for existing queued setup_main.sh (PID 2399381 if still alive)
if [ -n "${WAIT_PID:-}" ] && kill -0 "$WAIT_PID" 2>/dev/null; then
    log "WAITING_FOR_EXISTING_SETUP pid=$WAIT_PID"
    while kill -0 "$WAIT_PID" 2>/dev/null; do sleep 5; done
    log "EXISTING_SETUP_FINISHED"
fi

# Fallback: if bin-main/buster-wf-cc still missing, build under its own exclusive.sh hold
if [ ! -x "$WORK/bin-main/buster-wf-cc" ]; then
    log "RUN_SETUP_MAIN"
    EXCLUSIVE_OWNER="agy-arch10x" \
    EXCLUSIVE_TITLE="Wavefront 10x search: build main baseline" \
    EXCLUSIVE_LINK="$LINK" \
    "$HOME/buster-fast-bench/exclusive.sh" timeout -k 5 110 "$WORK/setup_main.sh" >> "$LOG" 2>&1
    log "SETUP_MAIN_RC=$?"
fi

# Hold A (~30s): main 8-corpus cold + stage baseline + WFR1 traces + empirical Linux kernel floor
log "QUEUE_HOLD_A"
EXCLUSIVE_OWNER="agy-arch10x" \
EXCLUSIVE_TITLE="Wavefront 10x search: Hold A (main 8-corpus + kernel floor)" \
EXCLUSIVE_LINK="$LINK" \
"$HOME/buster-fast-bench/exclusive.sh" timeout -k 5 110 bash -c "$WORK/hold1_main_baseline.sh && $WORK/hold2_kernel_floor.sh" >> "$LOG" 2>&1
log "HOLD_A_RC=$?"

# Hold B (~18s): backend 6-arm 3-pad shootout (8 real WFR1 + 5 adversarial + PMCs)
log "QUEUE_HOLD_B"
EXCLUSIVE_OWNER="agy-arch10x" \
EXCLUSIVE_TITLE="Wavefront 10x search: Hold B (backend 6-arm 3-pad shootout)" \
EXCLUSIVE_LINK="$LINK" \
"$HOME/buster-fast-bench/exclusive.sh" timeout -k 5 110 "$WORK/hold3_bodies.sh" >> "$LOG" 2>&1
log "HOLD_B_RC=$?"

# Hold C (~28s): non-strawman frontend (6-arm) + E2E streaming (3-arm) 3-pad shootout + PMCs
log "QUEUE_HOLD_C"
EXCLUSIVE_OWNER="agy-arch10x" \
EXCLUSIVE_TITLE="Wavefront 10x search: Hold C (frontend+E2E 3-pad shootout)" \
EXCLUSIVE_LINK="$LINK" \
"$HOME/buster-fast-bench/exclusive.sh" timeout -k 5 110 "$WORK/hold4_front_e2e.sh" >> "$LOG" 2>&1
log "HOLD_C_RC=$?"

log "QUEUE_DONE"
touch "$WORK/QUEUE_DONE"
