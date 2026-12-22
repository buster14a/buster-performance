module attributes {transform.with_named_sequence} {
  // The 16-bit dot product, whose sum may be reordered because it wraps
  func.func @k_dot_i16(%a: memref<4096xi16>, %b: memref<4096xi16>, %n: index) -> i32 {
    %zero = arith.constant 0 : i32
    %s = memref.alloca() : memref<i32>
    memref.store %zero, %s[] : memref<i32>
    linalg.generic {indexing_maps = [affine_map<(i) -> (i)>, affine_map<(i) -> (i)>, affine_map<(i) -> ()>], iterator_types = ["reduction"]} ins(%a, %b : memref<4096xi16>, memref<4096xi16>) outs(%s : memref<i32>) {
    ^bb0(%x: i16, %y: i16, %acc: i32):
      %x1 = arith.extsi %x : i16 to i32
      %y1 = arith.extsi %y : i16 to i32
      %p = arith.muli %x1, %y1 : i32
      %r = arith.addi %acc, %p : i32
      linalg.yield %r : i32
    }
    %v = memref.load %s[] : memref<i32>
    return %v : i32
  }
  transform.named_sequence @__transform_main(%m: !transform.any_op {transform.readonly}) {
    %g = transform.structured.match ops{["linalg.generic"]} in %m : (!transform.any_op) -> !transform.any_op
    %t, %l:1 = transform.structured.tile_using_for %g tile_sizes [32] : (!transform.any_op) -> (!transform.any_op, !transform.any_op)
    transform.structured.vectorize %t : !transform.any_op
    %v = transform.structured.match ops{["func.func"]} in %m : (!transform.any_op) -> !transform.any_op
    transform.apply_patterns to %v {
      transform.apply_patterns.vector.transfer_permutation_patterns
      transform.apply_patterns.vector.reorder_multi_reduction_dims lowering_strategy = "innerparallel"
      transform.apply_patterns.vector.multi_reduction_flattening lowering_strategy = "innerparallel"
      transform.apply_patterns.vector.multi_reduction_unrolling lowering_strategy = "innerparallel"
      transform.apply_patterns.canonicalization
    } : !transform.any_op
    %h = transform.structured.hoist_redundant_vector_transfers %v : (!transform.any_op) -> !transform.any_op
    transform.apply_patterns to %h {
      transform.apply_patterns.vector.transfer_to_scf full_unroll = true
      transform.apply_patterns.vector.lower_transfer max_transfer_rank = 1
      transform.apply_patterns.canonicalization
    } : !transform.any_op
    transform.yield
  }
}
