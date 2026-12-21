#pragma once

#include "tkit/serialization/yaml/codec.hpp"
#include "tkit/profiling/timespan.hpp"

namespace TKit
{
template <> struct YamlCodec<Timespan>
{
    static void Encode(YamlNode &node, const Timespan &tp)
    {
        node.Write(tp.AsNanoseconds());
    }
    TKIT_NO_DISCARD static YamlReadResult Decode(const ConstYamlNode &node, Timespan &tp)
    {
        if (!node.IsScalar())
            return YamlReadResult::Error(
                node.GetId(), YamlString::Format("[TOOLKIT][YAML] Failed to decode '{}' as a timespan: expected a "
                                                 "scalar, but got {}",
                                                 YamlGeneratePath(node), YamlDescribeNode(node)));

        u64 ns;
        TKIT_RETURN_IF_FAILED(node.TryRead(ns));
        tp = Timespan::FromNanoseconds(ns);
        return YamlReadResult::Ok();
    }
};
} // namespace TKit
