#!/bin/bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
set -eu -o pipefail; cd "$J"
bash joins-control.sh reg9 >reg9-control.tsv
bash joins-values.sh reg9 >reg9-values.tsv
bash joins-structure.sh reg9 >reg9-structure.tsv
wc -l reg9-*.tsv; date -u
