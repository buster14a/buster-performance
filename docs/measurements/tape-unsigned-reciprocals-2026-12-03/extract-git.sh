#!/usr/bin/env bash
set -euo pipefail
input=${1:?Git base85.c}
output=${2:?kernel output}
# The debug-disabled upstream logging macros, alphabet and complete encode_85 implementation.
awk '/^#define say\(a\) do/ || /^#define say1\(a,b\) do/ {print}
     /^static const char en85\[\] =/ {table=1} table {print} table && /^};/ {table=0}
     /^void encode_85\(/ {function_body=1} function_body {print} function_body && /^}/ {function_body=0}' "$input" > "$output"
