#pragma once
#include "../VulkanCacheFormat.hpp"
#include "../../RuntimeEffectFactory.hpp"
#include <array>
#include <cstring>

namespace NXKit::Internal::AndroidCacheFormat {
using namespace VulkanCacheFormat;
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
inline std::vector<uint8_t> encodeSources(const std::vector<RuntimeEffectSource>& sources) {
    std::vector<uint8_t> bytes;
    for (const auto& source : sources) {
        append64(bytes, source.blender ? 1 : 0);
        append64(bytes, source.source.size());
        bytes.insert(bytes.end(), source.source.begin(), source.source.end());
    }
    return bytes;
}
inline bool decodeSources(std::span<const uint8_t> bytes, std::vector<RuntimeEffectSource>& sources) {
    sources.clear();
    if (bytes.size() > maximumRuntimeSourceBytes) return false;
    while (!bytes.empty()) {
        if (bytes.size() < 16 || sources.size() >= maximumKnownRuntimeEffects) { sources.clear(); return false; }
        const auto kind = read64(bytes.first(8)), length = read64(bytes.subspan(8, 8));
        bytes = bytes.subspan(16);
        if (kind > 1 || !length || length > 1024 * 1024 || length > bytes.size()) {
            sources.clear(); return false;
        }
        sources.push_back({kind == 1, {reinterpret_cast<const char*>(bytes.data()), size_t(length)}});
        bytes = bytes.subspan(size_t(length));
    }
    return true;
}
inline bool decodeKeys(std::span<const uint8_t> bytes, std::vector<std::vector<uint8_t>>& keys) {
    keys.clear();
    size_t total = 0;
    while (!bytes.empty()) {
        if (bytes.size() < 8 || keys.size() >= 4096) { keys.clear(); return false; }
        const auto length = read64(bytes.first(8)); bytes = bytes.subspan(8);
        if (!length || length > 1024 * 1024 || length > bytes.size() || total + length > 4 * 1024 * 1024) {
            keys.clear(); return false;
        }
        keys.emplace_back(bytes.begin(), bytes.begin() + size_t(length));
        total += size_t(length); bytes = bytes.subspan(size_t(length));
    }
    return true;
}
inline bool decodeCatalogKeys(std::span<const uint8_t> bytes,
                              const std::vector<RuntimeEffectSource>& catalog,
                              std::vector<std::vector<uint8_t>>& keys) {
    keys.clear();
    if (bytes.size() < 16) return false;
    const auto count = read64(bytes.first(8));
    if (count > catalog.size()) return false;
    const std::vector<RuntimeEffectSource> prefix(catalog.begin(), catalog.begin() + count);
    if (checksum(encodeSources(prefix)) != read64(bytes.subspan(8, 8))) return false;
    return decodeKeys(bytes.subspan(16), keys);
}
}
