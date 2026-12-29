#if defined(__is_identifier)
unsigned char probe[] = { 97, 1,
#if __is_identifier(FILE)
1,
#else
0,
#endif
#if __is_identifier(L__FUNCSIG__)
1,
#else
0,
#endif
#if __is_identifier(L__FUNCTION__)
1,
#else
0,
#endif
#if __is_identifier(_Accum)
1,
#else
0,
#endif
#if __is_identifier(_Alignas)
1,
#else
0,
#endif
#if __is_identifier(_Alignof)
1,
#else
0,
#endif
#if __is_identifier(_Atomic)
1,
#else
0,
#endif
#if __is_identifier(_BitInt)
1,
#else
0,
#endif
#if __is_identifier(_Bool)
1,
#else
0,
#endif
#if __is_identifier(_Complex)
1,
#else
0,
#endif
#if __is_identifier(_Countof)
1,
#else
0,
#endif
#if __is_identifier(_Decimal128)
1,
#else
0,
#endif
#if __is_identifier(_Decimal32)
1,
#else
0,
#endif
#if __is_identifier(_Decimal64)
1,
#else
0,
#endif
#if __is_identifier(_Decimal64x)
1,
#else
0,
#endif
#if __is_identifier(_Defer)
1,
#else
0,
#endif
#if __is_identifier(_ExtInt)
1,
#else
0,
#endif
#if __is_identifier(_Float128)
1,
#else
0,
#endif
#if __is_identifier(_Float128x)
1,
#else
0,
#endif
#if __is_identifier(_Float16)
1,
#else
0,
#endif
#if __is_identifier(_Float32)
1,
#else
0,
#endif
#if __is_identifier(_Float32x)
1,
#else
0,
#endif
#if __is_identifier(_Float64)
1,
#else
0,
#endif
#if __is_identifier(_Float64x)
1,
#else
0,
#endif
#if __is_identifier(_Fract)
1,
#else
0,
#endif
#if __is_identifier(_Generic)
1,
#else
0,
#endif
#if __is_identifier(_Imaginary)
1,
#else
0,
#endif
#if __is_identifier(_Maxof)
1,
#else
0,
#endif
#if __is_identifier(_Minof)
1,
#else
0,
#endif
#if __is_identifier(_Nonnull)
1,
#else
0,
#endif
#if __is_identifier(_Noreturn)
1,
#else
0,
#endif
#if __is_identifier(_Null_unspecified)
1,
#else
0,
#endif
#if __is_identifier(_Nullable)
1,
#else
0,
#endif
#if __is_identifier(_Nullable_result)
1,
#else
0,
#endif
#if __is_identifier(_Sat)
1,
#else
0,
#endif
#if __is_identifier(_Static_assert)
1,
#else
0,
#endif
#if __is_identifier(_Thread_local)
1,
#else
0,
#endif
#if __is_identifier(__FUNCDNAME__)
1,
#else
0,
#endif
#if __is_identifier(__FUNCSIG__)
1,
#else
0,
#endif
#if __is_identifier(__FUNCTION__)
1,
#else
0,
#endif
#if __is_identifier(__GIMPLE)
1,
#else
0,
#endif
#if __is_identifier(__PHI)
1,
#else
0,
#endif
#if __is_identifier(__PRETTY_FUNCTION__)
1,
#else
0,
#endif
#if __is_identifier(__RTL)
1,
#else
0,
#endif
#if __is_identifier(__alignof)
1,
#else
0,
#endif
#if __is_identifier(__alignof__)
1,
#else
0,
#endif
#if __is_identifier(__array_extent)
1,
#else
0,
#endif
#if __is_identifier(__array_rank)
1,
#else
0,
#endif
#if __is_identifier(__asm)
1,
#else
0,
#endif
#if __is_identifier(__asm__)
1,
#else
0,
#endif
#if __is_identifier(__attribute)
1,
#else
0,
#endif
#if __is_identifier(__attribute__)
1,
#else
0,
#endif
#if __is_identifier(__auto_type)
1,
#else
0,
#endif
#if __is_identifier(__bf16)
1,
#else
0,
#endif
#if __is_identifier(__bool)
1,
#else
0,
#endif
#if __is_identifier(__bridge)
1,
#else
0,
#endif
#if __is_identifier(__bridge_retain)
1,
#else
0,
#endif
#if __is_identifier(__bridge_retained)
1,
#else
0,
#endif
#if __is_identifier(__bridge_transfer)
1,
#else
0,
#endif
#if __is_identifier(__builtin_COLUMN)
1,
#else
0,
#endif
#if __is_identifier(__builtin_FILE)
1,
#else
0,
#endif
#if __is_identifier(__builtin_FILE_NAME)
1,
#else
0,
#endif
#if __is_identifier(__builtin_FUNCSIG)
1,
#else
0,
#endif
#if __is_identifier(__builtin_FUNCTION)
1,
#else
0,
#endif
#if __is_identifier(__builtin_LINE)
1,
#else
0,
#endif
#if __is_identifier(__builtin_addressof)
1,
#else
0,
#endif
#if __is_identifier(__builtin_alignof)
1,
#else
0,
#endif
#if __is_identifier(__builtin_assoc_barrier)
1,
#else
0,
#endif
#if __is_identifier(__builtin_astype)
1,
#else
0,
#endif
#if __is_identifier(__builtin_available)
1,
#else
0,
#endif
#if __is_identifier(__builtin_bit_cast)
1,
#else
0,
#endif
#if __is_identifier(__builtin_c23_va_start)
1,
#else
0,
#endif
#if __is_identifier(__builtin_call_with_static_chain)
1,
#else
0,
#endif
#if __is_identifier(__builtin_choose_expr)
1,
#else
0,
#endif
#if __is_identifier(__builtin_complex)
1,
#else
0,
#endif
#if __is_identifier(__builtin_convertvector)
1,
#else
0,
#endif
#if __is_identifier(__builtin_counted_by_ref)
1,
#else
0,
#endif
#if __is_identifier(__builtin_ge_synthesizes_from_spaceship)
1,
#else
0,
#endif
#if __is_identifier(__builtin_gt_synthesizes_from_spaceship)
1,
#else
0,
#endif
#if __is_identifier(__builtin_has_attribute)
1,
#else
0,
#endif
#if __is_identifier(__builtin_hlsl_is_constant_buffer_element_compatible)
1,
#else
0,
#endif
#if __is_identifier(__builtin_hlsl_is_intangible)
1,
#else
0,
#endif
#if __is_identifier(__builtin_hlsl_is_scalarized_layout_compatible)
1,
#else
0,
#endif
#if __is_identifier(__builtin_hlsl_is_typed_resource_element_compatible)
1,
#else
0,
#endif
#if __is_identifier(__builtin_is_cpp_trivially_relocatable)
1,
#else
0,
#endif
#if __is_identifier(__builtin_is_implicit_lifetime)
1,
#else
0,
#endif
#if __is_identifier(__builtin_is_virtual_base_of)
1,
#else
0,
#endif
#if __is_identifier(__builtin_launder)
1,
#else
0,
#endif
#if __is_identifier(__builtin_le_synthesizes_from_spaceship)
1,
#else
0,
#endif
#if __is_identifier(__builtin_lt_synthesizes_from_spaceship)
1,
#else
0,
#endif
#if __is_identifier(__builtin_offsetof)
1,
#else
0,
#endif
#if __is_identifier(__builtin_omp_required_simd_align)
1,
#else
0,
#endif
#if __is_identifier(__builtin_operator_delete)
1,
#else
0,
#endif
#if __is_identifier(__builtin_operator_new)
1,
#else
0,
#endif
#if __is_identifier(__builtin_ptrauth_type_discriminator)
1,
#else
0,
#endif
#if __is_identifier(__builtin_shuffle)
1,
#else
0,
#endif
#if __is_identifier(__builtin_shufflevector)
1,
#else
0,
#endif
#if __is_identifier(__builtin_source_location)
1,
#else
0,
#endif
#if __is_identifier(__builtin_stdc_bit_ceil)
1,
#else
0,
#endif
#if __is_identifier(__builtin_stdc_bit_floor)
1,
#else
0,
#endif
#if __is_identifier(__builtin_stdc_bit_width)
1,
#else
0,
#endif
#if __is_identifier(__builtin_stdc_count_ones)
1,
#else
0,
#endif
#if __is_identifier(__builtin_stdc_count_zeros)
1,
#else
0,
#endif
#if __is_identifier(__builtin_stdc_first_leading_one)
1,
#else
0,
#endif
#if __is_identifier(__builtin_stdc_first_leading_zero)
1,
#else
0,
#endif
#if __is_identifier(__builtin_stdc_first_trailing_one)
1,
#else
0,
#endif
#if __is_identifier(__builtin_stdc_first_trailing_zero)
1,
#else
0,
#endif
#if __is_identifier(__builtin_stdc_has_single_bit)
1,
#else
0,
#endif
#if __is_identifier(__builtin_stdc_leading_ones)
1,
#else
0,
#endif
#if __is_identifier(__builtin_stdc_leading_zeros)
1,
#else
0,
#endif
#if __is_identifier(__builtin_stdc_rotate_left)
1,
#else
0,
#endif
#if __is_identifier(__builtin_stdc_rotate_right)
1,
#else
0,
#endif
#if __is_identifier(__builtin_stdc_trailing_ones)
1,
#else
0,
#endif
#if __is_identifier(__builtin_stdc_trailing_zeros)
1,
#else
0,
#endif
#if __is_identifier(__builtin_structured_binding_size)
1,
#else
0,
#endif
#if __is_identifier(__builtin_sycl_unique_stable_name)
1,
#else
0,
#endif
#if __is_identifier(__builtin_tgmath)
1,
#else
0,
#endif
#if __is_identifier(__builtin_types_compatible_p)
1,
#else
0,
#endif
#if __is_identifier(__builtin_va_arg)
1,
#else
0,
#endif
#if __is_identifier(__builtin_vectorelements)
1,
#else
0,
#endif
#if __is_identifier(__can_pass_in_regs)
1,
#else
0,
#endif
#if __is_identifier(__cdecl)
1,
#else
0,
#endif
#if __is_identifier(__char16_t)
1,
#else
0,
#endif
#if __is_identifier(__char32_t)
1,
#else
0,
#endif
#if __is_identifier(__complex)
1,
#else
0,
#endif
#if __is_identifier(__complex__)
1,
#else
0,
#endif
#if __is_identifier(__const)
1,
#else
0,
#endif
#if __is_identifier(__const__)
1,
#else
0,
#endif
#if __is_identifier(__constant)
1,
#else
0,
#endif
#if __is_identifier(__constinit)
1,
#else
0,
#endif
#if __is_identifier(__contract_assert)
1,
#else
0,
#endif
#if __is_identifier(__contravariant)
1,
#else
0,
#endif
#if __is_identifier(__covariant)
1,
#else
0,
#endif
#if __is_identifier(__datasizeof)
1,
#else
0,
#endif
#if __is_identifier(__declspec)
1,
#else
0,
#endif
#if __is_identifier(__decltype)
1,
#else
0,
#endif
#if __is_identifier(__extension__)
1,
#else
0,
#endif
#if __is_identifier(__fastcall)
1,
#else
0,
#endif
#if __is_identifier(__finally)
1,
#else
0,
#endif
#if __is_identifier(__float128)
1,
#else
0,
#endif
#if __is_identifier(__forceinline)
1,
#else
0,
#endif
#if __is_identifier(__fp16)
1,
#else
0,
#endif
#if __is_identifier(__func__)
1,
#else
0,
#endif
#if __is_identifier(__funcref)
1,
#else
0,
#endif
#if __is_identifier(__generic)
1,
#else
0,
#endif
#if __is_identifier(__global)
1,
#else
0,
#endif
#if __is_identifier(__has_nothrow_assign)
1,
#else
0,
#endif
#if __is_identifier(__has_nothrow_constructor)
1,
#else
0,
#endif
#if __is_identifier(__has_nothrow_copy)
1,
#else
0,
#endif
#if __is_identifier(__has_nothrow_move_assign)
1,
#else
0,
#endif
#if __is_identifier(__has_trivial_assign)
1,
#else
0,
#endif
#if __is_identifier(__has_trivial_constructor)
1,
#else
0,
#endif
#if __is_identifier(__has_trivial_copy)
1,
#else
0,
#endif
#if __is_identifier(__has_trivial_destructor)
1,
#else
0,
#endif
#if __is_identifier(__has_trivial_move_assign)
1,
#else
0,
#endif
#if __is_identifier(__has_trivial_move_constructor)
1,
#else
0,
#endif
#if __is_identifier(__has_unique_object_representations)
1,
#else
0,
#endif
#if __is_identifier(__has_virtual_destructor)
1,
#else
0,
#endif
#if __is_identifier(__ibm128)
1,
#else
0,
#endif
#if __is_identifier(__if_exists)
1,
#else
0,
#endif
#if __is_identifier(__if_not_exists)
1,
#else
0,
#endif
#if __is_identifier(__imag)
1,
#else
0,
#endif
#if __is_identifier(__imag__)
1,
#else
0,
#endif
#if __is_identifier(__include_macros)
1,
#else
0,
#endif
#if __is_identifier(__inline)
1,
#else
0,
#endif
#if __is_identifier(__inline__)
1,
#else
0,
#endif
#if __is_identifier(__int128)
1,
#else
0,
#endif
#if __is_identifier(__int16)
1,
#else
0,
#endif
#if __is_identifier(__int32)
1,
#else
0,
#endif
#if __is_identifier(__int64)
1,
#else
0,
#endif
#if __is_identifier(__int8)
1,
#else
0,
#endif
#if __is_identifier(__interface)
1,
#else
0,
#endif
#if __is_identifier(__is_abstract)
1,
#else
0,
#endif
#if __is_identifier(__is_aggregate)
1,
#else
0,
#endif
#if __is_identifier(__is_arithmetic)
1,
#else
0,
#endif
#if __is_identifier(__is_array)
1,
#else
0,
#endif
#if __is_identifier(__is_assignable)
1,
#else
0,
#endif
#if __is_identifier(__is_base_of)
1,
#else
0,
#endif
#if __is_identifier(__is_bitwise_cloneable)
1,
#else
0,
#endif
#if __is_identifier(__is_bounded_array)
1,
#else
0,
#endif
#if __is_identifier(__is_class)
1,
#else
0,
#endif
#if __is_identifier(__is_complete_type)
1,
#else
0,
#endif
#if __is_identifier(__is_compound)
1,
#else
0,
#endif
#if __is_identifier(__is_const)
1,
#else
0,
#endif
#if __is_identifier(__is_constructible)
1,
#else
0,
#endif
#if __is_identifier(__is_convertible)
1,
#else
0,
#endif
#if __is_identifier(__is_convertible_to)
1,
#else
0,
#endif
#if __is_identifier(__is_destructible)
1,
#else
0,
#endif
#if __is_identifier(__is_empty)
1,
#else
0,
#endif
#if __is_identifier(__is_enum)
1,
#else
0,
#endif
#if __is_identifier(__is_final)
1,
#else
0,
#endif
#if __is_identifier(__is_floating_point)
1,
#else
0,
#endif
#if __is_identifier(__is_function)
1,
#else
0,
#endif
#if __is_identifier(__is_fundamental)
1,
#else
0,
#endif
#if __is_identifier(__is_integral)
1,
#else
0,
#endif
#if __is_identifier(__is_interface_class)
1,
#else
0,
#endif
#if __is_identifier(__is_layout_compatible)
1,
#else
0,
#endif
#if __is_identifier(__is_literal)
1,
#else
0,
#endif
#if __is_identifier(__is_literal_type)
1,
#else
0,
#endif
#if __is_identifier(__is_lvalue_expr)
1,
#else
0,
#endif
#if __is_identifier(__is_lvalue_reference)
1,
#else
0,
#endif
#if __is_identifier(__is_member_function_pointer)
1,
#else
0,
#endif
#if __is_identifier(__is_member_object_pointer)
1,
#else
0,
#endif
#if __is_identifier(__is_member_pointer)
1,
#else
0,
#endif
#if __is_identifier(__is_nothrow_assignable)
1,
#else
0,
#endif
#if __is_identifier(__is_nothrow_constructible)
1,
#else
0,
#endif
#if __is_identifier(__is_nothrow_convertible)
1,
#else
0,
#endif
#if __is_identifier(__is_nothrow_destructible)
1,
#else
0,
#endif
#if __is_identifier(__is_object)
1,
#else
0,
#endif
#if __is_identifier(__is_pod)
1,
#else
0,
#endif
#if __is_identifier(__is_pointer)
1,
#else
0,
#endif
#if __is_identifier(__is_pointer_interconvertible_base_of)
1,
#else
0,
#endif
#if __is_identifier(__is_polymorphic)
1,
#else
0,
#endif
#if __is_identifier(__is_reference)
1,
#else
0,
#endif
#if __is_identifier(__is_rvalue_expr)
1,
#else
0,
#endif
#if __is_identifier(__is_rvalue_reference)
1,
#else
0,
#endif
#if __is_identifier(__is_same)
1,
#else
0,
#endif
#if __is_identifier(__is_same_as)
1,
#else
0,
#endif
#if __is_identifier(__is_scalar)
1,
#else
0,
#endif
#if __is_identifier(__is_scoped_enum)
1,
#else
0,
#endif
#if __is_identifier(__is_sealed)
1,
#else
0,
#endif
#if __is_identifier(__is_signed)
1,
#else
0,
#endif
#if __is_identifier(__is_standard_layout)
1,
#else
0,
#endif
#if __is_identifier(__is_trivial)
1,
#else
0,
#endif
#if __is_identifier(__is_trivially_assignable)
1,
#else
0,
#endif
#if __is_identifier(__is_trivially_constructible)
1,
#else
0,
#endif
#if __is_identifier(__is_trivially_copyable)
1,
#else
0,
#endif
#if __is_identifier(__is_trivially_destructible)
1,
#else
0,
#endif
#if __is_identifier(__is_trivially_equality_comparable)
1,
#else
0,
#endif
#if __is_identifier(__is_trivially_relocatable)
1,
#else
0,
#endif
#if __is_identifier(__is_unbounded_array)
1,
#else
0,
#endif
#if __is_identifier(__is_union)
1,
#else
0,
#endif
#if __is_identifier(__is_unsigned)
1,
#else
0,
#endif
#if __is_identifier(__is_void)
1,
#else
0,
#endif
#if __is_identifier(__is_volatile)
1,
#else
0,
#endif
#if __is_identifier(__kernel)
1,
#else
0,
#endif
#if __is_identifier(__kindof)
1,
#else
0,
#endif
#if __is_identifier(__label__)
1,
#else
0,
#endif
#if __is_identifier(__leave)
1,
#else
0,
#endif
#if __is_identifier(__local)
1,
#else
0,
#endif
#if __is_identifier(__module_private__)
1,
#else
0,
#endif
#if __is_identifier(__multiple_inheritance)
1,
#else
0,
#endif
#if __is_identifier(__noinline__)
1,
#else
0,
#endif
#if __is_identifier(__null)
1,
#else
0,
#endif
#if __is_identifier(__nullptr)
1,
#else
0,
#endif
#if __is_identifier(__ob_trap)
1,
#else
0,
#endif
#if __is_identifier(__ob_wrap)
1,
#else
0,
#endif
#if __is_identifier(__objc_no)
1,
#else
0,
#endif
#if __is_identifier(__objc_yes)
1,
#else
0,
#endif
#if __is_identifier(__pascal)
1,
#else
0,
#endif
#if __is_identifier(__pixel)
1,
#else
0,
#endif
#if __is_identifier(__preprocessed_import)
1,
#else
0,
#endif
#if __is_identifier(__preprocessed_module)
1,
#else
0,
#endif
#if __is_identifier(__private)
1,
#else
0,
#endif
#if __is_identifier(__private_extern__)
1,
#else
0,
#endif
#if __is_identifier(__private_macro)
1,
#else
0,
#endif
#if __is_identifier(__ptr32)
1,
#else
0,
#endif
#if __is_identifier(__ptr64)
1,
#else
0,
#endif
#if __is_identifier(__ptrauth)
1,
#else
0,
#endif
#if __is_identifier(__public_macro)
1,
#else
0,
#endif
#if __is_identifier(__read_only)
1,
#else
0,
#endif
#if __is_identifier(__read_write)
1,
#else
0,
#endif
#if __is_identifier(__real)
1,
#else
0,
#endif
#if __is_identifier(__real__)
1,
#else
0,
#endif
#if __is_identifier(__reference_binds_to_temporary)
1,
#else
0,
#endif
#if __is_identifier(__reference_constructs_from_temporary)
1,
#else
0,
#endif
#if __is_identifier(__reference_converts_from_temporary)
1,
#else
0,
#endif
#if __is_identifier(__regcall)
1,
#else
0,
#endif
#if __is_identifier(__restrict)
1,
#else
0,
#endif
#if __is_identifier(__restrict__)
1,
#else
0,
#endif
#if __is_identifier(__signed)
1,
#else
0,
#endif
#if __is_identifier(__signed__)
1,
#else
0,
#endif
#if __is_identifier(__single_inheritance)
1,
#else
0,
#endif
#if __is_identifier(__sptr)
1,
#else
0,
#endif
#if __is_identifier(__stdcall)
1,
#else
0,
#endif
#if __is_identifier(__super)
1,
#else
0,
#endif
#if __is_identifier(__thiscall)
1,
#else
0,
#endif
#if __is_identifier(__thread)
1,
#else
0,
#endif
#if __is_identifier(__transaction_atomic)
1,
#else
0,
#endif
#if __is_identifier(__transaction_cancel)
1,
#else
0,
#endif
#if __is_identifier(__transaction_relaxed)
1,
#else
0,
#endif
#if __is_identifier(__try)
1,
#else
0,
#endif
#if __is_identifier(__typeof)
1,
#else
0,
#endif
#if __is_identifier(__typeof__)
1,
#else
0,
#endif
#if __is_identifier(__typeof_unqual)
1,
#else
0,
#endif
#if __is_identifier(__typeof_unqual__)
1,
#else
0,
#endif
#if __is_identifier(__unaligned)
1,
#else
0,
#endif
#if __is_identifier(__unknown_anytype)
1,
#else
0,
#endif
#if __is_identifier(__uptr)
1,
#else
0,
#endif
#if __is_identifier(__uuidof)
1,
#else
0,
#endif
#if __is_identifier(__vector)
1,
#else
0,
#endif
#if __is_identifier(__vectorcall)
1,
#else
0,
#endif
#if __is_identifier(__virtual_inheritance)
1,
#else
0,
#endif
#if __is_identifier(__volatile)
1,
#else
0,
#endif
#if __is_identifier(__volatile__)
1,
#else
0,
#endif
#if __is_identifier(__w64)
1,
#else
0,
#endif
#if __is_identifier(__wchar_t)
1,
#else
0,
#endif
#if __is_identifier(__write_only)
1,
#else
0,
#endif
#if __is_identifier(_alignof)
1,
#else
0,
#endif
#if __is_identifier(_asm)
1,
#else
0,
#endif
#if __is_identifier(_cdecl)
1,
#else
0,
#endif
#if __is_identifier(_declspec)
1,
#else
0,
#endif
#if __is_identifier(_fastcall)
1,
#else
0,
#endif
#if __is_identifier(_finally)
1,
#else
0,
#endif
#if __is_identifier(_forceinline)
1,
#else
0,
#endif
#if __is_identifier(_inline)
1,
#else
0,
#endif
#if __is_identifier(_int16)
1,
#else
0,
#endif
#if __is_identifier(_int32)
1,
#else
0,
#endif
#if __is_identifier(_int64)
1,
#else
0,
#endif
#if __is_identifier(_int8)
1,
#else
0,
#endif
#if __is_identifier(_leave)
1,
#else
0,
#endif
#if __is_identifier(_multiple_inheritance)
1,
#else
0,
#endif
#if __is_identifier(_pascal)
1,
#else
0,
#endif
#if __is_identifier(_ptr32)
1,
#else
0,
#endif
#if __is_identifier(_ptr64)
1,
#else
0,
#endif
#if __is_identifier(_restrict)
1,
#else
0,
#endif
#if __is_identifier(_stdcall)
1,
#else
0,
#endif
#if __is_identifier(_thiscall)
1,
#else
0,
#endif
#if __is_identifier(_try)
1,
#else
0,
#endif
#if __is_identifier(_unaligned)
1,
#else
0,
#endif
#if __is_identifier(_uptr)
1,
#else
0,
#endif
#if __is_identifier(_uuidof)
1,
#else
0,
#endif
#if __is_identifier(_vectorcall)
1,
#else
0,
#endif
#if __is_identifier(_virtual_inheritance)
1,
#else
0,
#endif
#if __is_identifier(_w64)
1,
#else
0,
#endif
#if __is_identifier(addrspace_cast)
1,
#else
0,
#endif
#if __is_identifier(alignas)
1,
#else
0,
#endif
#if __is_identifier(alignof)
1,
#else
0,
#endif
#if __is_identifier(and)
1,
#else
0,
#endif
#if __is_identifier(and_eq)
1,
#else
0,
#endif
#if __is_identifier(asm)
1,
#else
0,
#endif
#if __is_identifier(assert)
1,
#else
0,
#endif
#if __is_identifier(assign)
1,
#else
0,
#endif
#if __is_identifier(atomic)
1,
#else
0,
#endif
#if __is_identifier(atomic_cancel)
1,
#else
0,
#endif
#if __is_identifier(atomic_commit)
1,
#else
0,
#endif
#if __is_identifier(atomic_noexcept)
1,
#else
0,
#endif
#if __is_identifier(auto)
1,
#else
0,
#endif
#if __is_identifier(autoreleasepool)
1,
#else
0,
#endif
#if __is_identifier(available)
1,
#else
0,
#endif
#if __is_identifier(bitand)
1,
#else
0,
#endif
#if __is_identifier(bitor)
1,
#else
0,
#endif
#if __is_identifier(bool)
1,
#else
0,
#endif
#if __is_identifier(break)
1,
#else
0,
#endif
#if __is_identifier(bycopy)
1,
#else
0,
#endif
#if __is_identifier(byref)
1,
#else
0,
#endif
#if __is_identifier(case)
1,
#else
0,
#endif
#if __is_identifier(catch)
1,
#else
0,
#endif
#if __is_identifier(cbuffer)
1,
#else
0,
#endif
#if __is_identifier(char)
1,
#else
0,
#endif
#if __is_identifier(char16_t)
1,
#else
0,
#endif
#if __is_identifier(char32_t)
1,
#else
0,
#endif
#if __is_identifier(char8_t)
1,
#else
0,
#endif
#if __is_identifier(class)
1,
#else
0,
#endif
#if __is_identifier(co_await)
1,
#else
0,
#endif
#if __is_identifier(co_return)
1,
#else
0,
#endif
#if __is_identifier(co_yield)
1,
#else
0,
#endif
#if __is_identifier(column_major)
1,
#else
0,
#endif
#if __is_identifier(compatibility_alias)
1,
#else
0,
#endif
#if __is_identifier(compl)
1,
#else
0,
#endif
#if __is_identifier(concept)
1,
#else
0,
#endif
#if __is_identifier(const)
1,
#else
0,
#endif
#if __is_identifier(const_cast)
1,
#else
0,
#endif
#if __is_identifier(constant)
1,
#else
0,
#endif
#if __is_identifier(consteval)
1,
#else
0,
#endif
#if __is_identifier(constexpr)
1,
#else
0,
#endif
#if __is_identifier(constinit)
1,
#else
0,
#endif
#if __is_identifier(continue)
1,
#else
0,
#endif
#if __is_identifier(contract_assert)
1,
#else
0,
#endif
#if __is_identifier(copy)
1,
#else
0,
#endif
#if __is_identifier(decltype)
1,
#else
0,
#endif
#if __is_identifier(default)
1,
#else
0,
#endif
#if __is_identifier(define)
1,
#else
0,
#endif
#if __is_identifier(defined)
1,
#else
0,
#endif
#if __is_identifier(defs)
1,
#else
0,
#endif
#if __is_identifier(delete)
1,
#else
0,
#endif
#if __is_identifier(do)
1,
#else
0,
#endif
#if __is_identifier(double)
1,
#else
0,
#endif
#if __is_identifier(double_t)
1,
#else
0,
#endif
#if __is_identifier(dynamic)
1,
#else
0,
#endif
#if __is_identifier(dynamic_cast)
1,
#else
0,
#endif
#if __is_identifier(elif)
1,
#else
0,
#endif
#if __is_identifier(elifdef)
1,
#else
0,
#endif
#if __is_identifier(elifndef)
1,
#else
0,
#endif
#if __is_identifier(else)
1,
#else
0,
#endif
#if __is_identifier(embed)
1,
#else
0,
#endif
#if __is_identifier(encode)
1,
#else
0,
#endif
#if __is_identifier(end)
1,
#else
0,
#endif
#if __is_identifier(endif)
1,
#else
0,
#endif
#if __is_identifier(enum)
1,
#else
0,
#endif
#if __is_identifier(error)
1,
#else
0,
#endif
#if __is_identifier(explicit)
1,
#else
0,
#endif
#if __is_identifier(export)
1,
#else
0,
#endif
#if __is_identifier(extern)
1,
#else
0,
#endif
#if __is_identifier(false)
1,
#else
0,
#endif
#if __is_identifier(finally)
1,
#else
0,
#endif
#if __is_identifier(float)
1,
#else
0,
#endif
#if __is_identifier(float_t)
1,
#else
0,
#endif
#if __is_identifier(for)
1,
#else
0,
#endif
#if __is_identifier(friend)
1,
#else
0,
#endif
#if __is_identifier(generic)
1,
#else
0,
#endif
#if __is_identifier(getter)
1,
#else
0,
#endif
#if __is_identifier(global)
1,
#else
0,
#endif
#if __is_identifier(goto)
1,
#else
0,
#endif
#if __is_identifier(groupshared)
1,
#else
0,
#endif
#if __is_identifier(half)
1,
#else
0,
#endif
#if __is_identifier(ident)
1,
#else
0,
#endif
#if __is_identifier(if)
1,
#else
0,
#endif
#if __is_identifier(ifdef)
1,
#else
0,
#endif
#if __is_identifier(ifndef)
1,
#else
0,
#endif
#if __is_identifier(implementation)
1,
#else
0,
#endif
#if __is_identifier(import)
1,
#else
0,
#endif
#if __is_identifier(in)
1,
#else
0,
#endif
#if __is_identifier(include)
1,
#else
0,
#endif
#if __is_identifier(include_next)
1,
#else
0,
#endif
#if __is_identifier(inline)
1,
#else
0,
#endif
#if __is_identifier(inout)
1,
#else
0,
#endif
#if __is_identifier(int)
1,
#else
0,
#endif
#if __is_identifier(interface)
1,
#else
0,
#endif
#if __is_identifier(jmp_buf)
1,
#else
0,
#endif
#if __is_identifier(kernel)
1,
#else
0,
#endif
#if __is_identifier(line)
1,
#else
0,
#endif
#if __is_identifier(local)
1,
#else
0,
#endif
#if __is_identifier(long)
1,
#else
0,
#endif
#if __is_identifier(module)
1,
#else
0,
#endif
#if __is_identifier(mutable)
1,
#else
0,
#endif
#if __is_identifier(namespace)
1,
#else
0,
#endif
#if __is_identifier(new)
1,
#else
0,
#endif
#if __is_identifier(noexcept)
1,
#else
0,
#endif
#if __is_identifier(nonatomic)
1,
#else
0,
#endif
#if __is_identifier(nonnull)
1,
#else
0,
#endif
#if __is_identifier(not)
1,
#else
0,
#endif
#if __is_identifier(not_eq)
1,
#else
0,
#endif
#if __is_identifier(null_resettable)
1,
#else
0,
#endif
#if __is_identifier(null_unspecified)
1,
#else
0,
#endif
#if __is_identifier(nullable)
1,
#else
0,
#endif
#if __is_identifier(nullptr)
1,
#else
0,
#endif
#if __is_identifier(oneway)
1,
#else
0,
#endif
#if __is_identifier(operator)
1,
#else
0,
#endif
#if __is_identifier(optional)
1,
#else
0,
#endif
#if __is_identifier(or)
1,
#else
0,
#endif
#if __is_identifier(or_eq)
1,
#else
0,
#endif
#if __is_identifier(ordinary_name_24)
1,
#else
0,
#endif
#if __is_identifier(out)
1,
#else
0,
#endif
#if __is_identifier(package)
1,
#else
0,
#endif
#if __is_identifier(pipe)
1,
#else
0,
#endif
#if __is_identifier(pragma)
1,
#else
0,
#endif
#if __is_identifier(private)
1,
#else
0,
#endif
#if __is_identifier(property)
1,
#else
0,
#endif
#if __is_identifier(protected)
1,
#else
0,
#endif
#if __is_identifier(protocol)
1,
#else
0,
#endif
#if __is_identifier(public)
1,
#else
0,
#endif
#if __is_identifier(read_only)
1,
#else
0,
#endif
#if __is_identifier(read_write)
1,
#else
0,
#endif
#if __is_identifier(readonly)
1,
#else
0,
#endif
#if __is_identifier(readwrite)
1,
#else
0,
#endif
#if __is_identifier(register)
1,
#else
0,
#endif
#if __is_identifier(reinterpret_cast)
1,
#else
0,
#endif
#if __is_identifier(required)
1,
#else
0,
#endif
#if __is_identifier(requires)
1,
#else
0,
#endif
#if __is_identifier(restrict)
1,
#else
0,
#endif
#if __is_identifier(retain)
1,
#else
0,
#endif
#if __is_identifier(return)
1,
#else
0,
#endif
#if __is_identifier(row_major)
1,
#else
0,
#endif
#if __is_identifier(sccs)
1,
#else
0,
#endif
#if __is_identifier(selector)
1,
#else
0,
#endif
#if __is_identifier(setter)
1,
#else
0,
#endif
#if __is_identifier(short)
1,
#else
0,
#endif
#if __is_identifier(sigjmp_buf)
1,
#else
0,
#endif
#if __is_identifier(signed)
1,
#else
0,
#endif
#if __is_identifier(sizeof)
1,
#else
0,
#endif
#if __is_identifier(static)
1,
#else
0,
#endif
#if __is_identifier(static_assert)
1,
#else
0,
#endif
#if __is_identifier(static_cast)
1,
#else
0,
#endif
#if __is_identifier(struct)
1,
#else
0,
#endif
#if __is_identifier(switch)
1,
#else
0,
#endif
#if __is_identifier(synchronized)
1,
#else
0,
#endif
#if __is_identifier(synthesize)
1,
#else
0,
#endif
#if __is_identifier(tbuffer)
1,
#else
0,
#endif
#if __is_identifier(template)
1,
#else
0,
#endif
#if __is_identifier(this)
1,
#else
0,
#endif
#if __is_identifier(thread_local)
1,
#else
0,
#endif
#if __is_identifier(throw)
1,
#else
0,
#endif
#if __is_identifier(true)
1,
#else
0,
#endif
#if __is_identifier(try)
1,
#else
0,
#endif
#if __is_identifier(typedef)
1,
#else
0,
#endif
#if __is_identifier(typeid)
1,
#else
0,
#endif
#if __is_identifier(typename)
1,
#else
0,
#endif
#if __is_identifier(typeof)
1,
#else
0,
#endif
#if __is_identifier(typeof_unqual)
1,
#else
0,
#endif
#if __is_identifier(ucontext_t)
1,
#else
0,
#endif
#if __is_identifier(unassert)
1,
#else
0,
#endif
#if __is_identifier(undef)
1,
#else
0,
#endif
#if __is_identifier(union)
1,
#else
0,
#endif
#if __is_identifier(unsigned)
1,
#else
0,
#endif
#if __is_identifier(using)
1,
#else
0,
#endif
#if __is_identifier(vec_step)
1,
#else
0,
#endif
#if __is_identifier(virtual)
1,
#else
0,
#endif
#if __is_identifier(void)
1,
#else
0,
#endif
#if __is_identifier(volatile)
1,
#else
0,
#endif
#if __is_identifier(warning)
1,
#else
0,
#endif
#if __is_identifier(wchar_t)
1,
#else
0,
#endif
#if __is_identifier(while)
1,
#else
0,
#endif
#if __is_identifier(write_only)
1,
#else
0,
#endif
#if __is_identifier(xor)
1,
#else
0,
#endif
#if __is_identifier(xor_eq)
1,
#else
0,
#endif
98 };
#else
unsigned char probe[] = { 97, 0, 98 };
#endif
