// FIR filter in the vector dialect: 64 outputs at a time, and every output adds its taps in order.
module attributes {transform.with_named_sequence} {
  func.func @plain_fir_f32_nofma(%y: memref<4096xf32>, %x: memref<4160xf32>, %h: memref<64xf32>, %no: index, %nt: index) {
    %c0 = arith.constant 0 : index
    %c1 = arith.constant 1 : index
    %c64 = arith.constant 64 : index
    %c4096 = arith.constant 4096 : index
    %pad = arith.constant 0.0 : f32
    %zero = arith.constant dense<0.0> : vector<64xf32>
    scf.for %i = %c0 to %c4096 step %c64 {
      %sum = scf.for %j = %c0 to %c64 step %c1 iter_args(%s = %zero) -> (vector<64xf32>) {
        %t = memref.load %h[%j] : memref<64xf32>
        %hv = vector.broadcast %t : f32 to vector<64xf32>
        %at = arith.addi %i, %j : index
        %xv = vector.transfer_read %x[%at], %pad {in_bounds = [true]} : memref<4160xf32>, vector<64xf32>
        %p = arith.mulf %hv, %xv : vector<64xf32>
        %r = arith.addf %s, %p : vector<64xf32>
        scf.yield %r : vector<64xf32>
      }
      vector.transfer_write %sum, %y[%i] {in_bounds = [true]} : vector<64xf32>, memref<4096xf32>
    }
    return
  }
  transform.named_sequence @__transform_main(%m: !transform.any_op {transform.readonly}) { transform.yield }
}
