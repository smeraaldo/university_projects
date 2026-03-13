# Students should learn
- templates and their specialization and partial specialization;
- techniques for manipulating types and data during program compilation;
- learn about constexpr and discover that more and more elements from the standard library have this designation in subsequent standards, e.g., std::max since C++14;
- techniques for dealing with templates with a variable number of arguments;
- elements from the standard library that help with the above, e.g., type_traits;
- learn about the concept of perfect forwarding (using &&, std::forward);
- the meaning of decltype(auto);
- understand basic concepts.

# Command
The standard library includes a function template, std::invoke, used, among other things, to call functions with specified arguments. Implement the function template invoke_forall, which will repeatedly call std::invoke. The declaration of this template should look like this:

template<typename... Args> constexpr result_type invoke_forall(Args&&... args);

where result_type will depend on the argument types. The implementation should enforce the concept of at least one argument.

C++11 introduced the concept of a tuple-like type. A type T is said to be tuple-like if a specialization std::tuple_size<T> is defined for it, inheriting from std::integral_constant. The arity of such a type is defined by std::tuple_size_v<T>.

We say that an argument arg is gettable if its bare type T (i.e., a type without the const and volatile specifiers and without the & and && references) is a tuple and that the std::get<i> function can be applied to this argument for i = 0, ..., std::tuple_size_v<T> - 1.

If no argument to invoke_forall(arg1, ..., argn) is gettable, then such a call should be equivalent to std::invoke(arg1, ..., argn). Otherwise, all gettable arguments should have the same arity (denoted by m), and m std::invoke calls should be made. Then the ith call (i = 0, ..., m - 1) should pass std::get<i> to std::invoke if the corresponding argument is extractable, and the original argument if the corresponding argument is not extractable. The result should be some res object, such that std::get<i>(res) will be the result of the ith call to std::invoke. If the result of the ith call is void, the behavior of std::get<i>(res) is undefined. Furthermore, if the result types of all std::invoke calls are the same, the result of invoke_forall should satisfy the concept of std::ranges::random_access_range.

The above invoke_forall specification prevents passing an extractable object directly to std::invoke. To enable this, the following function template must be implemented:

template <typename T> constexpr type protect_arg(T&&);

where the type is also designable. If the jth argument of invoke_forall is protect_arg(argj), then in each call to std::invoke, the jth argument should be argj, maintaining perfect forwarding.

Note: If the arguments to invoke_forall imply at least two calls to std::invoke and there is a regular (non-tuple) argument that is an rvalue, remember that an rvalue can only be passed once, so in other calls, it is necessary to create a copy of this argument before passing it to std::invoke. We assume that such an argument has both a copy and a move constructor defined.