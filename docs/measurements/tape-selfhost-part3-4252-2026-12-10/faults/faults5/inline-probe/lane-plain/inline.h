// The header of a lane's two units (#4252): its declaration of lane_inline without `inline` takes the inline-only mark
// from the unit's earlier inline declaration, a symbol older than the declaration's record.
int lane_inline(int);
extern int lane_inline_w;
