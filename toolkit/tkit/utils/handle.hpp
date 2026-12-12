#pragma once

#include "tkit/utils/limits.hpp"
#include <fmt/format.h>

namespace TKit
{
template <typename Tag, usize Width> struct Handle
{
    using Type = u<Width>;
    static constexpr Type NullVal = Limits<Type>::Max();
    static constexpr Handle Null = Handle{NullVal};

    constexpr Handle() = default;
    constexpr explicit Handle(const Type val) : Value(val)
    {
    }
    constexpr operator Handle() const
    {
        return Value;
    }

    friend constexpr bool operator==(Handle, Handle) = default;

    Type Value = NullVal;
};

template <typename Tag1, typename Tag2, usize Width1, usize Width2>
    requires(!std::is_same_v<Tag1, Tag2> || Width1 != Width2)
bool operator==(Handle<Tag1, Width1>, Handle<Tag2, Width2>) = delete;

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
