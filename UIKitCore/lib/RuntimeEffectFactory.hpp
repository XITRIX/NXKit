#pragma once
#include "include/effects/SkRuntimeEffect.h"
#include <string>
#include <vector>
#include <utility>

namespace NXKit::Internal {
// The pinned Skia reserves 100 stable user-effect slots. Uncatalogued effects
// retain normal runtime compilation rather than shifting existing stable keys.
inline constexpr size_t maximumKnownRuntimeEffects = 100;
inline constexpr size_t maximumRuntimeSourceBytes = 4 * 1024 * 1024;
struct RuntimeEffectSource {
    bool blender = false;
    std::string source;
    bool operator==(const RuntimeEffectSource&) const = default;
};
#if defined(PLATFORM_ANDROID) || defined(__SWITCH__)
SkRuntimeEffect::Result makeRuntimeShader(SkString);
SkRuntimeEffect::Result makeRuntimeBlender(SkString);
std::vector<RuntimeEffectSource> runtimeEffectSources();
void snapshotRuntimeEffects(std::vector<RuntimeEffectSource>&, std::vector<sk_sp<SkRuntimeEffect>>&);
// Updates both vectors to the installed catalog, preserving live stable indices.
void installRuntimeEffectSources(std::vector<RuntimeEffectSource>&, std::vector<sk_sp<SkRuntimeEffect>>&);
#else
inline SkRuntimeEffect::Result makeRuntimeShader(SkString source) {
    return SkRuntimeEffect::MakeForShader(std::move(source));
}
inline SkRuntimeEffect::Result makeRuntimeBlender(SkString source) {
    return SkRuntimeEffect::MakeForBlender(std::move(source));
}
#endif
}
