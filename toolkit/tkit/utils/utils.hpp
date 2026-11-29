#pragma once

#include "tkit/utils/alias.hpp"
#include "tkit/preprocessor/system.hpp"
#include "tkit/preprocessor/utils.hpp"

#define TKIT_EACH_LIKE_DECLARE(...)                                                                                    \
    constexpr bool __tkit_has_ret_val = std::is_same_v<std::invoke_result_t<__VA_ARGS__>, bool>

#define TKIT_EACH_LIKE_DECIDE(expr)                                                                                    \
    if constexpr (__tkit_has_ret_val)                                                                                  \
    {                                                                                                                  \
        if (!(expr))                                                                                                   \
            return false;                                                                                              \
    }                                                                                                                  \
    else                                                                                                               \
        expr

#define TKIT_EACH_LIKE_END(ret)                                                                                        \
    if constexpr (__tkit_has_ret_val)                                                                                  \
        return ret;                                                                                                    \
    else                                                                                                               \
        return;

namespace TKit
{
template <typename T0, typename... T> constexpr bool HasDuplicateTypes()
{
    if constexpr (sizeof...(T) == 0)
        return false;
    else
        return (std::is_same_v<T0, T> || ...) || HasDuplicateTypes<T...>();
}

template <typename T0, typename P0, typename... P> constexpr bool IsTypeContained()
{
    if constexpr (sizeof...(P) == 0)
        return std::is_same_v<T0, P0>;
    else
        return std::is_same_v<T0, P0> || IsTypeContained<T0, P...>();
}

template <typename T0, typename P0, typename... P> constexpr usize GetTypeIndex()
{
    if constexpr (std::is_same_v<T0, P0>)
        return 0;
    else if constexpr (sizeof...(P) != 0)
        return 1 + GetTypeIndex<T0, P...>();
}

inline const char *GetEnvironmentVariable(const char *name)
{
    TKIT_COMPILER_WARNING_IGNORE_PUSH()
    TKIT_MSVC_WARNING_IGNORE(4996)
    TKIT_CLANG_WARNING_IGNORE("-Wdeprecated-declarations")
    return std::getenv(name);
    TKIT_COMPILER_WARNING_IGNORE_POP()
}

template <typename T, typename U> struct Pair
{
    T First;
    U Second;
};

} // namespace TKit
