module attributes {transform.with_named_sequence} {
  // d[i] = (s[i-1] + 2 s[i] + s[i+1] + 2) >> 2 on bytes
  func.func @k_stencil3_u8(%d: memref<8192xi8>, %s: memref<8192xi8>, %n: index) {
    %dv = memref.subview %d[1] [8190] [1] : memref<8192xi8> to memref<8190xi8, strided<[1], offset: 1>>
    %a = memref.subview %s[0] [8190] [1] : memref<8192xi8> to memref<8190xi8, strided<[1]>>
    %b = memref.subview %s[1] [8190] [1] : memref<8192xi8> to memref<8190xi8, strided<[1], offset: 1>>
    %c = memref.subview %s[2] [8190] [1] : memref<8192xi8> to memref<8190xi8, strided<[1], offset: 2>>
    linalg.generic {indexing_maps = [affine_map<(i) -> (i)>, affine_map<(i) -> (i)>, affine_map<(i) -> (i)>, affine_map<(i) -> (i)>], iterator_types = ["parallel"]} ins(%a, %b, %c : memref<8190xi8, strided<[1]>>, memref<8190xi8, strided<[1], offset: 1>>, memref<8190xi8, strided<[1], offset: 2>>) outs(%dv : memref<8190xi8, strided<[1], offset: 1>>) {
    ^bb0(%p: i8, %q: i8, %r: i8, %o: i8):
      %two = arith.constant 2 : i16
      %p1 = arith.extui %p : i8 to i16
      %q1 = arith.extui %q : i8 to i16
      %r1 = arith.extui %r : i8 to i16
      %q2 = arith.muli %q1, %two : i16
      %s1 = arith.addi %p1, %q2 : i16
      %s2 = arith.addi %s1, %r1 : i16
      %s3 = arith.addi %s2, %two : i16
      %s4 = arith.shrui %s3, %two : i16
      %t = arith.trunci %s4 : i16 to i8
      linalg.yield %t : i8
    }
    return
  }
  transform.named_sequence @__transform_main(%m: !transform.any_op {transform.readonly}) {
    %g = transform.structured.match ops{["linalg.generic"]} in %m : (!transform.any_op) -> !transform.any_op
    %t, %l:1 = transform.structured.tile_using_for %g tile_sizes [64] : (!transform.any_op) -> (!transform.any_op, !transform.any_op)
    transform.structured.vectorize %t vector_sizes [64] : !transform.any_op
    %v = transform.structured.match ops{["func.func"]} in %m : (!transform.any_op) -> !transform.any_op
    transform.apply_patterns to %v {
      transform.apply_patterns.vector.transfer_permutation_patterns
      transform.apply_patterns.vector.lower_masked_transfers
      transform.apply_patterns.vector.materialize_masks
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
