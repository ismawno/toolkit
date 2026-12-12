#pragma once

#include "tkit/utils/limits.hpp"
#include <fmt/format.h>

namespace TKit
{
struct BaseTag;
template <typename Tag, Integer Type = usize> struct Handle
{
    static constexpr Type Null = Limits<Type>::Max();

    constexpr Handle() = default;

    template <typename OtherTag>
        requires(std::is_same_v<std::remove_cvref_t<OtherTag>, BaseTag>)
    constexpr Handle(const Handle<OtherTag, Type> handle) : Value(handle.Value)
    {
    }

    constexpr explicit Handle(const Type val) : Value(val)
    {
    }
    constexpr explicit operator Type() const
    {
        return Value;
    }

    template <typename OtherTag>
        requires(std::is_same_v<std::remove_cvref_t<OtherTag>, BaseTag>)
    constexpr operator Handle<OtherTag, Type>() const
    {
        return Handle<OtherTag, Type>{Value};
    }

    Type Value = Null;
};
template <Integer Type = usize> using BaseHandle = Handle<BaseTag, Type>;
template <Integer Type = usize> constexpr BaseHandle<Type> NullHandle{BaseHandle<Type>::Null};

template <typename Tag1, typename Tag2, Integer Type1, Integer Type2>
constexpr bool CanCompareHandle =
    (std::is_same_v<Tag1, BaseTag> || std::is_same_v<Tag2, BaseTag> || std::is_same_v<Tag1, Tag2>) &&
    std::is_same_v<Type1, Type2>;

template <typename Tag1, typename Tag2, Integer Type1, Integer Type2>
    requires(CanCompareHandle<Tag1, Tag2, Type1, Type2>)
constexpr bool operator==(const Handle<Tag1, Type1> l, const Handle<Tag2, Type2> r)
{
    return l.Value == r.Value;
}
template <typename Tag1, typename Tag2, Integer Type1, Integer Type2>
    requires(!CanCompareHandle<Tag1, Tag2, Type1, Type2>)
constexpr bool operator==(const Handle<Tag1, Type1>, const Handle<Tag2, Type2>) = delete;

} // namespace TKit

template <typename Tag, TKit::Integer Type> struct fmt::formatter<TKit::Handle<Tag, Type>> : fmt::formatter<Type>
{
    auto format(const TKit::Handle<Tag, Type> h, fmt::format_context &ctx) const
    {
        if (h.Value == TKit::Handle<Tag, Type>::Null)
            return fmt::format_to(ctx.out(), "null");
        return fmt::formatter<Type>::format(h.Value, ctx);
    }
};
template <typename Tag, TKit::Integer Type> struct std::hash<TKit::Handle<Tag, Type>>
{
    std::size_t operator()(const TKit::Handle<Tag, Type> h) const
    {
        return std::hash<Type>()(h.Value);
    }
};
