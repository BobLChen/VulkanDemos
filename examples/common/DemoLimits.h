#pragma once

#include "Common/Common.h"
#include <limits>
#include <stdexcept>

namespace demo
{
    // ImGui list sizes and selected indices use signed integers.
    inline int32 CheckedInt32(uint64 value)
    {
        if (value > (std::numeric_limits<int32>::max)())
        {
            throw std::overflow_error("Value exceeds int32 range");
        }
        return static_cast<int32>(value);
    }

    // Vulkan draw counts, descriptor counts and dynamic offsets use 32-bit fields.
    inline uint32 CheckedUint32(uint64 value)
    {
        if (value > (std::numeric_limits<uint32>::max)())
        {
            throw std::overflow_error("Value exceeds Vulkan uint32 range");
        }
        return static_cast<uint32>(value);
    }
}
