# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Apply to fixtures.sh, then use in obj mode only.
/^    base=.*group.*name/a\
    printf 'U %s-%s\\n' "$group" "$name"
s/> "\$base.log" 2>\&1/2> "$base.log"/
