#pragma once
#include "../VulkanRuntimeEffectCache.hpp"
#include <array>
#include <cstring>

namespace NXKit::Internal::AndroidCacheFormat {
using namespace VulkanRuntimeEffectCache;
inline constexpr std::string_view nativeMagic = "NXAVP001", catalogMagic = "NXAVE001", keyMagic = "NXAVK001";
inline uint32_t read32(std::span<const uint8_t> bytes) {
    return uint32_t(bytes[0]) | uint32_t(bytes[1]) << 8 | uint32_t(bytes[2]) << 16 | uint32_t(bytes[3]) << 24;
}
inline bool compatibleNative(std::span<const uint8_t> bytes, uint32_t vendor, uint32_t device,
                             uint32_t driver, const std::array<uint8_t, 16>& uuid) {
    return bytes.size() >= 40 && read64(bytes.first(8)) == driver && read32(bytes.subspan(8)) == 32
        && read32(bytes.subspan(12)) == 1 && read32(bytes.subspan(16)) == vendor
        && read32(bytes.subspan(20)) == device
        && std::equal(uuid.begin(), uuid.end(), bytes.begin() + 24);
}
}
