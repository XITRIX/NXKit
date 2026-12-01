#include "RuntimeEffectFactory.hpp"
#include <algorithm>
#include <mutex>

namespace NXKit::Internal {
namespace {
std::mutex mutex;
std::vector<RuntimeEffectSource> sources;
std::vector<sk_sp<SkRuntimeEffect>> effects;
bool installed = false;
sk_sp<SkRuntimeEffect> find(const RuntimeEffectSource& source) {
    const auto found = std::find(sources.begin(), sources.end(), source);
    return found == sources.end() ? nullptr : effects[size_t(found - sources.begin())];
}
SkRuntimeEffect::Result make(SkString source, bool blender) {
    RuntimeEffectSource descriptor{blender, std::string(source.c_str(), source.size())};
    {
        std::lock_guard lock(mutex);
        if (auto prepared = find(descriptor)) return {std::move(prepared), {}};
    }
    auto result = blender ? SkRuntimeEffect::MakeForBlender(source) : SkRuntimeEffect::MakeForShader(source);
    if (!result.effect || descriptor.source.size() > 1024 * 1024) return result;
    std::lock_guard lock(mutex);
    // Another compilation thread can have installed the same source meanwhile.
    if (auto prepared = find(descriptor)) result.effect = std::move(prepared);
    else {
        size_t bytes = 0;
        for (const auto& existing : sources) bytes += existing.source.size() + 16;
        if (sources.size() < maximumKnownRuntimeEffects && bytes + descriptor.source.size() + 16 <= maximumRuntimeSourceBytes) {
            sources.push_back(std::move(descriptor));
            effects.push_back(result.effect);
        }
    }
    return result;
}
}
SkRuntimeEffect::Result makeRuntimeShader(SkString source) { return make(std::move(source), false); }
SkRuntimeEffect::Result makeRuntimeBlender(SkString source) { return make(std::move(source), true); }
std::vector<RuntimeEffectSource> runtimeEffectSources() {
    std::lock_guard lock(mutex);
    return sources;
}
void snapshotRuntimeEffects(std::vector<RuntimeEffectSource>& catalog,
                            std::vector<sk_sp<SkRuntimeEffect>>& prepared) {
    std::lock_guard lock(mutex);
    catalog = sources;
    prepared = effects;
}
void installRuntimeEffectSources(std::vector<RuntimeEffectSource>& restored,
                                std::vector<sk_sp<SkRuntimeEffect>>& prepared) {
    if (restored.size() != prepared.size()) return;
    std::lock_guard lock(mutex);
    auto previous = std::move(sources);
    auto previousEffects = std::move(effects);
    // Initial registration follows the persisted catalog. A later Context must
    // preserve live indices: static material effects can outlive cache eviction.
    sources = installed ? previous : restored;
    effects = installed ? previousEffects : prepared;
    for (size_t i = 0; i < sources.size(); ++i) {
        const auto found = std::find(previous.begin(), previous.end(), sources[i]);
        if (found != previous.end()) effects[i] = previousEffects[size_t(found - previous.begin())];
    }
    size_t bytes = 0;
    for (const auto& source : sources) bytes += source.source.size() + 16;
    const auto& additions = installed ? restored : previous;
    const auto& additionEffects = installed ? prepared : previousEffects;
    for (size_t i = 0; i < additions.size(); ++i) {
        const auto& source = additions[i];
        if (sources.size() < maximumKnownRuntimeEffects && bytes + source.source.size() + 16 <= maximumRuntimeSourceBytes
            && std::find(sources.begin(), sources.end(), source) == sources.end()) {
            bytes += source.source.size() + 16;
            sources.push_back(source);
            effects.push_back(additionEffects[i]);
        }
    }
    installed = true;
    restored = sources;
    prepared = effects;
}
}
