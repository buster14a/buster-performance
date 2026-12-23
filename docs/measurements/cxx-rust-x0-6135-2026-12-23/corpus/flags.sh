# Sourced: x0_flags NAME prints a unit's compiler flags, x0_src NAME its source. X0 is the frozen corpus.
x0_row() { awk -F'\t' -v n="$1" '$1 == n' "$X0/units.tsv"; }
x0_src() { echo "$X0/$(x0_row "$1" | cut -f3)"; }
x0_flags()
{
    local extra
    extra=$(x0_row "$1" | cut -f4)
    echo "-std=$(x0_row "$1" | cut -f2) -nostdinc -nostdinc++ ${extra:+-I$X0/${extra#-I}} -isystem $X0/inc/c++/13 -isystem $X0/inc/x86_64-linux-gnu/c++/13 -isystem $X0/inc/c++/13/backward -isystem $X0/clang -isystem $X0/inc/x86_64-linux-gnu -isystem $X0/inc"
}
x0_units() { cut -f1 "$X0/units.tsv"; }
