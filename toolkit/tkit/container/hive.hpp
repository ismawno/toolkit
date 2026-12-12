#pragma once

#include "tkit/container/arena_array.hpp"
#include "tkit/container/dynamic_array.hpp"
#include "tkit/container/stack_array.hpp"
#include "tkit/container/static_array.hpp"
#include "tkit/container/tier_array.hpp"
#include "tkit/container/span.hpp"
#include "tkit/utils/handle.hpp"

namespace TKit
{
template <typename T> using HiveId = Handle<T, usize>;
template <typename T, typename Id, typename AllocState> class Hive
{
  public:
    using ValueType = T;
    using IdType = Id;
    using IntegerAllocState = AllocState::template Rebind<usize>;
    using IdAllocState = AllocState::template Rebind<Id>;

    constexpr Hive() = default;

    template <std::input_iterator IdxIt, std::input_iterator IdIt>
    constexpr Hive(const IdxIt idxBegin, const IdxIt idxEnd, const IdIt idBegin, const IdIt idEnd)
        : m_Indices(idxBegin, idxEnd), m_Ids(idBegin, idEnd)
    {
        TKIT_ASSERT(m_Indices.GetSize() == m_Ids.GetSize(),
                    "[TOOLKIT][HIVE] Indices and ids sizes must be equal, but are {} and {}", m_Indices.GetSize(),
                    m_Ids.GetSize());
#ifdef TKIT_ENABLE_ENSURE
        for (usize id = 0; id < m_Indices.GetSize(); ++id)
        {
            TKIT_ENSURE(m_Ids[m_Indices[id]] == Id{id},
                        "[TOOLKIT][HIVE] To specify indices and ids, they must satisfy ids[indices[id]] == id, however "
                        "found ids[indices[id = {}] = {}] = {} != id = {}",
                        id, m_Indices[id], m_Ids[m_Indices[id]], id);
        }
#endif
    }

    constexpr Hive(const Span<const usize> indices, const Span<const Id> ids) : m_Indices(indices), m_Ids(ids)
    {
        TKIT_ASSERT(indices.GetSize() == ids.GetSize(),
                    "[TOOLKIT][HIVE] Indices and ids sizes must be equal, but are {} and {}", m_Indices.GetSize(),
                    indices.GetSize(), ids.GetSize());
#ifdef TKIT_ENABLE_ENSURE
        for (usize id = 0; id < m_Indices.GetSize(); ++id)
        {
            TKIT_ENSURE(m_Ids[m_Indices[id]] == Id{id},
                        "[TOOLKIT][HIVE] To specify indices and ids, they must satisfy ids[indices[id]] == id, however "
                        "found ids[indices[id = {}] = {}] = {} != id = {}",
                        id, m_Indices[id], m_Ids[m_Indices[id]], id);
        }
#endif
    }

    constexpr Hive(const Hive &) = default;
    constexpr Hive(Hive &&) = default;

    constexpr Hive &operator=(const Hive &) = default;
    constexpr Hive &operator=(Hive &&) = default;

    template <typename OtherAlloc>
    constexpr Hive(const Hive<T, Id, OtherAlloc> &other)
        : m_Dense(other.m_Dense), m_Indices(other.m_Indices), m_Ids(other.m_Ids)
    {
    }

    template <typename OtherAlloc>
    constexpr Hive(Hive<T, Id, OtherAlloc> &&other)
        : m_Dense(std::move(other.m_Dense)), m_Indices(std::move(other.m_Indices)), m_Ids(std::move(other.m_Ids))
    {
    }

    template <typename OtherAlloc> constexpr Hive &operator=(const Hive<T, Id, OtherAlloc> &other)
    {
        m_Dense = other.m_Dense;
        m_Indices = other.m_Indices;
        m_Ids = other.m_Ids;
        return *this;
    }

    template <typename OtherAlloc> constexpr Hive &operator=(Hive<T, Id, OtherAlloc> &&other)
    {
        m_Dense = std::move(other.m_Dense);
        m_Indices = std::move(other.m_Indices);
        m_Ids = std::move(other.m_Ids);
        return *this;
    }

#define CHECK_ID_EXISTS(id)                                                                                            \
    TKIT_ASSERT((id).Value < m_Indices.GetSize(),                                                                      \
                "[TOOLKIT][HIVE] The id {} does not exist in the hive, as it exceeds the indices size ({})", id,       \
                m_Indices.GetSize());                                                                                  \
    TKIT_ASSERT(                                                                                                       \
        m_Indices[(id).Value] < m_Dense.GetSize(),                                                                     \
        "[TOOLKIT][HIVE] The id {} does not exist in the hive, as indices[id = {}] = {} exceeds data size ({})", id,   \
        id, m_Indices[(id).Value], m_Dense.GetSize())

    constexpr const T &At(const Id id) const
    {
        CHECK_ID_EXISTS(id);
        return m_Dense[m_Indices[id.Value]];
    }
    constexpr T &At(const Id id)
    {
        CHECK_ID_EXISTS(id);
        return m_Dense[m_Indices[id.Value]];
    }

    constexpr const T &operator[](const Id id) const
    {
        return At(id);
    }
    constexpr T &operator[](const Id id)
    {
        return At(id);
    }

    constexpr const T &AtByIndex(const usize idx) const
    {
        return m_Dense[idx];
    }
    constexpr T &AtByIndex(const usize idx)
    {
        return m_Dense[idx];
    }

    constexpr const T *Get(const Id id) const
    {
        return Contains(id) ? &At(id) : nullptr;
    }
    constexpr T *Get(const Id id)
    {
        return Contains(id) ? &At(id) : nullptr;
    }

    constexpr const T *GetByIndex(const usize idx) const
    {
        return idx < m_Dense.GetSize() ? &AtByIndex(idx) : nullptr;
    }
    constexpr T *GetByIndex(const usize idx)
    {
        return idx < m_Dense.GetSize() ? &AtByIndex(idx) : nullptr;
    }

    constexpr void Reserve(const usize capacity)
    {
        m_Dense.Reserve(capacity);
        m_Indices.Reserve(capacity);
        m_Ids.Reserve(capacity);
    }

    constexpr bool Contains(const Id id) const
    {
        return id.Value < m_Indices.GetSize() && m_Indices[id.Value] < m_Dense.GetSize();
    }
    constexpr bool IsValidIndex(const usize idx) const
    {
        return idx < m_Dense.GetSize();
    }

    constexpr void Clear()
    {
        m_Dense.Clear();
    }
    constexpr void ClearAll()
    {
        m_Dense.Clear();
        m_Indices.Clear();
        m_Ids.Clear();
    }

#define EMIT_LOOP(...)                                                                                                 \
    for (usize i = 0; i < m_Indices.GetSize(); ++i)                                                                    \
    {                                                                                                                  \
        const Id id{i};                                                                                                \
        const usize idx = m_Indices[i];                                                                                \
        if (IsValidIndex(idx))                                                                                         \
        {                                                                                                              \
            TKIT_EACH_LIKE_DECIDE(func(__VA_ARGS__));                                                                  \
        }                                                                                                              \
    }

#define ITERATE_BY_INSERTION_ORDER(type)                                                                               \
    if constexpr (std::is_invocable_v<F, Id, type>)                                                                    \
    {                                                                                                                  \
        TKIT_EACH_LIKE_DECLARE(F, Id, type);                                                                           \
        EMIT_LOOP(id, AtByIndex(idx));                                                                                 \
        TKIT_EACH_LIKE_END(true)                                                                                       \
    }                                                                                                                  \
    else if constexpr (std::is_invocable_v<F, Id>)                                                                     \
    {                                                                                                                  \
        TKIT_EACH_LIKE_DECLARE(F, Id);                                                                                 \
        EMIT_LOOP(id);                                                                                                 \
        TKIT_EACH_LIKE_END(true)                                                                                       \
    }                                                                                                                  \
    else                                                                                                               \
    {                                                                                                                  \
        TKIT_EACH_LIKE_DECLARE(F, type);                                                                               \
        EMIT_LOOP(AtByIndex(idx));                                                                                     \
        TKIT_EACH_LIKE_END(true)                                                                                       \
    }

    template <typename F> auto IterateByInsertionOrder(F func)
    {
        ITERATE_BY_INSERTION_ORDER(T &)
    }
    template <typename F> auto IterateByInsertionOrder(F func) const
    {
        ITERATE_BY_INSERTION_ORDER(const T &)
    }

#undef ITERATE_BY_INSERTION_ORDER
#undef EMIT_LOOP

    constexpr const Array<usize, IntegerAllocState> &GetIndices() const
    {
        return m_Indices;
    }
    constexpr const Array<Id, IdAllocState> &GetIds() const
    {
        return m_Ids;
    }
    constexpr Span<const Id> GetValidIds() const
    {
        return Span<const Id>{m_Ids.GetData(), m_Dense.GetSize()};
    }

    constexpr usize GetIndex(const Id id) const
    {
        return m_Indices[id.Value];
    }
    constexpr Id GetId(const usize index) const
    {
        return m_Ids[index];
    }

    constexpr const T *GetData() const
    {
        return m_Dense.GetData();
    }
    constexpr T *GetData()
    {
        return m_Dense.GetData();
    }

    constexpr T *begin()
    {
        return m_Dense.begin();
    }
    constexpr T *end()
    {
        return m_Dense.end();
    }

    constexpr const T *begin() const
    {
        return m_Dense.begin();
    }
    constexpr const T *end() const
    {
        return m_Dense.end();
    }

    constexpr usize GetSize() const
    {
        return m_Dense.GetSize();
    }
    constexpr usize GetCapacity() const
    {
        return m_Dense.GetCapacity();
    }
    constexpr usz GetBytes() const
    {
        return m_Dense.GetBytes();
    }

    constexpr bool IsEmpty() const
    {
        return m_Dense.IsEmpty();
    }
    constexpr bool IsFull() const
    {
        return m_Dense.IsFull();
    }

    constexpr Id GetNextId() const
    {
        const usize size = m_Dense.GetSize();
        const usize idxs = m_Indices.GetSize();

        TKIT_ASSERT(
            size <= idxs,
            "[TOOLKIT][HIVE] Data constainer size ({}) must be smaller or equal to index/id container size ({})", size,
            idxs);

        return size == idxs ? Id{size} : m_Ids[size];
    }

    template <typename... Args>
        requires std::constructible_from<T, Args...>
    constexpr Id Insert(Args &&...args)
    {
        const usize size = m_Dense.GetSize();
        const usize idxs = m_Indices.GetSize();
        TKIT_ASSERT(idxs == m_Ids.GetSize(), "[TOOLKIT][HIVE] Indices size ({}) and ids size ({}) mismatch", idxs,
                    m_Ids.GetSize());
        TKIT_ASSERT(
            size <= idxs,
            "[TOOLKIT][HIVE] Data constainer size ({}) must be smaller or equal to index/id container size ({})", size,
            idxs);
        m_Dense.Append(std::forward<Args>(args)...);
        if (size == idxs)
        {
            m_Indices.Append(size);
            m_Ids.Append(Id{size});
            return Id{size};
        }
        return m_Ids[size];
    }

    constexpr void Remove(const Id id)
    {
        CHECK_ID_EXISTS(id);
        const usize idx = m_Indices[id.Value];
        const usize last = m_Dense.GetSize() - 1;
        if (idx == last)
        {
            m_Dense.Pop();
            return;
        }
        const Id lid = m_Ids[last];
        m_Dense.RemoveUnordered(m_Dense.begin() + idx);
        m_Indices[id.Value] = last;
        m_Indices[lid.Value] = idx;
        std::swap(m_Ids[idx], m_Ids[last]);
    }
    constexpr bool TryRemove(const Id id)
    {
        if (Contains(id))
        {
            Remove(id);
            return true;
        }
        return false;
    }
#undef CHECK_ID_EXISTS

  private:
    Array<T, AllocState> m_Dense{};
    Array<usize, IntegerAllocState> m_Indices{};
    Array<Id, IdAllocState> m_Ids{};

    template <typename U, typename OtherId, typename OtherAlloc> friend class Hive;
};
template <typename T, typename Id = HiveId<T>> using ArenaHive = Hive<T, Id, ArenaAllocation<T>>;
template <typename T, typename Id = HiveId<T>> using DynamicHive = Hive<T, Id, DynamicAllocation<T>>;
template <typename T, typename Id = HiveId<T>> using StackHive = Hive<T, Id, StackAllocation<T>>;
template <typename T, typename Id = HiveId<T>> using TierHive = Hive<T, Id, TierAllocation<T>>;

template <typename T, usize Capacity, typename Id = HiveId<T>>
using StaticHive = Hive<T, Id, StaticAllocation<T, Capacity>>;
} // namespace TKit
