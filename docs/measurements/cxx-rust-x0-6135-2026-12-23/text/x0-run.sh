# Sourced: x0_text BIN UNIT runs the C++ front end once on a unit, with the engine's flags for clang's search order.
x0_text()
{
    local bin=$1 unit=$2 std
    std=$(x0_row "$unit" | cut -f2)
    X0_STD=$std "$bin" -nostdinc $(x0_flags "$unit" | sed 's/-std=[^ ]*//; s/-nostdinc++//; s/-nostdinc//') -include "$GEN/delta-$std.h" -c "$(x0_src "$unit")" -o /dev/null
}
