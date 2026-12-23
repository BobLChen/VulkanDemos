#pragma once

#include "Common/Common.h"
#include <limits>
#include <stdexcept>

namespace demo
{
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
