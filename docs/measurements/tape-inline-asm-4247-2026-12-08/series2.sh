#!/bin/bash
. ./env.sh
bash scripts/setup.sh && echo setup-done
bash scripts/census.sh && echo census-done
bash scripts/compile-job.sh sqliteplain 11 && echo g2-done
bash scripts/compile-job.sh musl 11 && echo musl-compile-done
bash scripts/musl-link.sh && echo musl-link-done
bash scripts/runtime-job.sh musl 21 && echo musl-run-done
echo series-done
