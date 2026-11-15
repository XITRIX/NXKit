#include "platforms/android/AndroidCacheFormat.hpp"
#include <cstdlib>
#include <iostream>
using namespace NXKit::Internal;
using namespace NXKit::Internal::AndroidCacheFormat;
static void require(bool value) { if (!value) std::abort(); }
int main() {
    const std::string abi(64, 'a');
    std::vector<RuntimeEffectSource> sources{{false, "shader A"}, {true, "blender B"}}, restored;
    auto catalog = encodeSources(sources);
    require(decodeSources(catalog, restored) && restored == sources);
    for (size_t n = 1; n < 16; ++n) require(!decodeSources(std::span(catalog).first(n), restored));
    auto invalid = catalog; invalid[0] = 2;
    require(!decodeSources(invalid, restored) && restored.empty());
    invalid = catalog; invalid[8] = 255;
    require(!decodeSources(invalid, restored));
    std::vector<uint8_t> keys;
    append64(keys, sources.size()); append64(keys, checksum(catalog));
    append64(keys, 3); keys.insert(keys.end(), {1, 2, 3});
    std::vector<std::vector<uint8_t>> decoded;
    require(decodeCatalogKeys(keys, sources, decoded) && decoded.size() == 1);
    auto appended = sources; appended.push_back({false, "new shader"});
    require(decodeCatalogKeys(keys, appended, decoded));
    std::swap(appended[0], appended[1]);
    require(!decodeCatalogKeys(keys, appended, decoded) && decoded.empty());
    require(!decodeCatalogKeys(keys, {sources.front()}, decoded));
    invalid = keys; invalid.pop_back();
    require(!decodeCatalogKeys(invalid, sources, decoded));
    std::vector<uint8_t> native;
    for (uint64_t word : {7ull, (1ull << 32) | 32ull, (99ull << 32) | 42ull}) append64(native, word);
    std::array<uint8_t, 16> uuid{}; uuid[0] = 123;
    native.insert(native.end(), uuid.begin(), uuid.end());
    require(compatibleNative(native, 42, 99, 7, uuid));
    require(!compatibleNative(native, 42, 99, 8, uuid));
    require(!compatibleNative(native, 41, 99, 7, uuid));
    uuid[1] = 1; require(!compatibleNative(native, 42, 99, 7, uuid));
    for (size_t n = 0; n < native.size(); ++n)
        require(!compatibleNative(std::span(native).first(n), 42, 99, 7, {}));
    const auto envelope = encode(native, nativeMagic, abi);
    require(decode(envelope, nativeMagic, abi).size() == native.size());
    require(decode(envelope, nativeMagic, std::string(64, 'b')).empty());
    for (size_t n = 0; n < envelope.size(); ++n) {
        auto corrupt = envelope; corrupt[n] ^= 0x80;
        require(decode(corrupt, nativeMagic, abi).empty());
    }
    std::cout << "PASS: Android cache ABI, integrity, GPU/driver identity, effect catalogs and key validation\n";
}
