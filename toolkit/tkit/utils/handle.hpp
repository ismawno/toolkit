#pragma once

#include "tkit/utils/limits.hpp"
#include <fmt/format.h>

namespace TKit
{
struct BaseTag;
template <typename Tag, usize Width> struct Handle
{
    using Type = u<Width>;
    static constexpr Type NullVal = Limits<Type>::Max();

    constexpr Handle() = default;

    template <typename OtherTag>
        requires(std::is_same_v<std::remove_cvref_t<OtherTag>, BaseTag>)
    constexpr Handle(const Handle<OtherTag, Width> handle) : Value(handle.Value)
    {
    }

    constexpr explicit Handle(const Type val) : Value(val)
    {
    }
    constexpr operator Type() const
    {
        return Value;
    }

    template <typename OtherTag>
        requires(std::is_same_v<std::remove_cvref_t<OtherTag>, BaseTag>)
    constexpr operator Handle<OtherTag, Width>() const
    {
        return Handle<OtherTag, Width>{Value};
    }

    Type Value = NullVal;
};
template <usize Width> using BaseHandle = Handle<BaseTag, Width>;
template <usize Width> constexpr BaseHandle<Width> NullHandle{BaseHandle<Width>::NullVal};

template <typename Tag1, typename Tag2, usize Width1, usize Width2>
constexpr bool CanCompareHandle =
    (std::is_same_v<Tag1, BaseTag> || std::is_same_v<Tag2, BaseTag> || std::is_same_v<Tag1, Tag2>) && Width1 == Width2;

template <typename Tag1, typename Tag2, usize Width1, usize Width2>
    requires(CanCompareHandle<Tag1, Tag2, Width1, Width2>)
constexpr bool operator==(const Handle<Tag1, Width1> l, const Handle<Tag2, Width2> r)
{
    return l.Value == r.Value;
}
template <typename Tag1, typename Tag2, usize Width1, usize Width2>
    requires(!CanCompareHandle<Tag1, Tag2, Width1, Width2>)
constexpr bool operator==(const Handle<Tag1, Width1>, const Handle<Tag2, Width2>) = delete;

} // namespace TKit

template <typename Tag, TKit::usize Width>
struct fmt::formatter<TKit::Handle<Tag, Width>> : fmt::formatter<typename TKit::Handle<Tag, Width>::Type>
{
    auto format(const TKit::Handle<Tag, Width> h, fmt::format_context &ctx) const
    {
        if (h.Value == TKit::Handle<Tag, Width>::Null)
            return fmt::format_to(ctx.out(), "null");
        return fmt::formatter<typename TKit::Handle<Tag, Width>::Type>::format(h.Value, ctx);
    }
};
