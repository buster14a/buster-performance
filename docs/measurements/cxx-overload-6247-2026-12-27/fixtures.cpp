void select_arity(int);
void select_arity(int, int);
void select_arity(int, int, int);

void select_defaulted(int, int = 0);
void select_defaulted(int, int, int);

template <typename T>
void select_value_pair(T, T);
void select_value_pair(int, long);

template <typename T>
void deduce_single_value(T);
void deduce_single_value(double);

void select_reference(int&);
void select_reference(int&&);

void select_const_reference(int&);
void select_const_reference(const int&);

void select_pointer(int*);
void select_pointer(const int*);

void select_char_conversion(int);
void select_char_conversion(long);

void select_float_conversion(double);
void select_float_conversion(long double);

void select_exact_or_promoted(char);
void select_exact_or_promoted(int);

void select_ordinary_or_template(int);
template <typename T>
void select_ordinary_or_template(T);

void run_overload_fixtures(int value,
                           const int const_value,
                           int* mutable_ptr,
                           const int* const_ptr,
                           char character,
                           float single)
{
    select_arity(1); // select_arity(int) wins by arity
    select_arity(1, 2); // select_arity(int, int) wins by arity
    select_arity(1, 2, 3); // select_arity(int, int, int) wins by arity
    select_defaulted(1); // select_defaulted(int, int) wins using the default second argument
    select_defaulted(1, 2); // select_defaulted(int, int) wins with both arguments explicit
    select_defaulted(1, 2, 3); // select_defaulted(int, int, int) wins by arity
    select_value_pair(1, 2); // template select_value_pair<int>(int, int) wins exact over fallback conversion
    select_value_pair(1, 2L); // select_value_pair(int, long) wins because repeated T deduction conflicts
    deduce_single_value(const_value); // template deduce_single_value<int>(int) wins with top-level const stripped
    select_reference(value); // select_reference(int&) wins for mutable lvalue
    select_reference(7); // select_reference(int&&) wins for rvalue
    select_const_reference(value); // select_const_reference(int&) wins as less cv-qualified for mutable lvalue
    select_const_reference(const_value); // select_const_reference(const int&) wins for const lvalue
    select_const_reference(7); // select_const_reference(const int&) wins because rvalue cannot bind int&
    select_pointer(mutable_ptr); // select_pointer(int*) wins exact over qualification conversion to const int*
    select_pointer(const_ptr); // select_pointer(const int*) wins because int* cannot drop const
    select_char_conversion(character); // select_char_conversion(int) wins by promotion over conversion to long
    select_float_conversion(single); // select_float_conversion(double) wins by promotion over conversion to long double
    select_exact_or_promoted(character); // select_exact_or_promoted(char) wins exact over int promotion
    select_exact_or_promoted(value); // select_exact_or_promoted(int) wins exact over char conversion
    select_ordinary_or_template(value); // non-template select_ordinary_or_template(int) wins equally good template T=int
    select_ordinary_or_template(11.5); // template select_ordinary_or_template<double>(double) wins exact over int conversion
}
