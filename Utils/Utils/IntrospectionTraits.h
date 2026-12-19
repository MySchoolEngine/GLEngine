#pragma once

#include <type_traits>

namespace Utils {
// Allows to inspect type and owning class
// Example:
// template <auto PositionMember>
// 		requires(std::is_member_object_pointer_v<decltype(PositionMember)>)
// class Container {
// 		using Traits = Utils::member_pointer_traits<decltype(PositionMember)>;
// 	using ObjectType   = typename Traits::class_type;
// 	using MemberType = typename Traits::member_type;
template <class> struct member_pointer_traits;

template <class C, class M> struct member_pointer_traits<M C::*> {
	static_assert(!std::is_function_v<M>, "member_pointer_traits expects a pointer-to-data-member, not a pointer-to-member-function");

	using class_type  = C; // the class the pointed-to member belongs to
	using member_type = M; // the type of the pointed-to data member
};

// Lets a container accept either a pointer-to-data-member or a pointer-to-member-function as its
// `auto` template parameter, and fetch the value through one uniform call, without the container
// itself caring which kind of member it was handed.
// Example:
// template <auto ValueMember>
// class Container {
// 		using Traits    = Utils::member_value_traits<decltype(ValueMember)>;
// 		using ObjectType = typename Traits::class_type;
// 		using ValueType  = typename Traits::member_type;
//
// 		const ValueType& Get(const ObjectType& object) const { return Traits::get(object, ValueMember); }
// };
// Container<&Foo::member> a; // reads Foo::member directly
// Container<&Foo::Getter> b; // reads Foo::Getter() instead, same call site as above
template <class> struct member_value_traits;

// Pointer-to-data-member: reads the member directly.
template <class C, class M>
	requires(!std::is_function_v<M>)
struct member_value_traits<M C::*> : member_pointer_traits<M C::*> {
	static const M& get(const C& o, M C::* property) { return o.*property; } // returns the data member itself, by reference
};

// Pointer to a const, zero-argument member function returning `const M&`: reads the value through
// a getter instead of a data member.
template <class C, class M> struct member_value_traits<M& (C::*)() const> {
	using class_type  = C; // the class the getter belongs to
	using member_type = M; // the type the getter returns, with the reference stripped off

	static const member_type& get(const class_type& o, const M& (C::*method)() const) { return (o.*method)(); } // calls the getter, forwarding its reference
};
}

