#!/bin/bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
set -eu -o pipefail; cd "$J"
bash joins-control.sh reg10 >reg10-control.tsv
bash joins-values.sh reg10 attr_place own_align request_align >reg10-values.tsv
bash joins-structure.sh reg10 >reg10-structure.tsv
wc -l reg10-*.tsv; date -u
