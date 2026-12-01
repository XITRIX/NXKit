#include "RuntimeEffectFactory.hpp"
#include <cstdlib>
#include <iostream>
#include <thread>
using namespace NXKit::Internal;
static void require(bool value) { if (!value) std::abort(); }
int main() {
    const SkString source("uniform half4 color; half4 main(float2 p) { return color; }");
    auto prepared = SkRuntimeEffect::MakeForShader(source);
    require(bool(prepared.effect));
    auto early = makeRuntimeShader(SkString("half4 main(float2 p) { return half4(1,0,0,1); }"));
    require(bool(early.effect));
    std::vector<RuntimeEffectSource> catalog{{false, source.c_str()}};
    std::vector<sk_sp<SkRuntimeEffect>> preparedEffects{prepared.effect};
    installRuntimeEffectSources(catalog, preparedEffects);
    require(catalog.size() == 2 && catalog.front().source == source.c_str());
    require(preparedEffects.back() == early.effect);
    auto first = makeRuntimeShader(source), second = makeRuntimeShader(source);
    require(first.effect == prepared.effect && second.effect == first.effect);
    require(runtimeEffectSources() == catalog);
    auto invalid = makeRuntimeShader(SkString("this is invalid SkSL"));
    require(!invalid.effect && !invalid.errorText.isEmpty());
    require(runtimeEffectSources() == catalog);
    const SkString blend("half4 main(half4 src, half4 dst) { return src + dst * (1-src.a); }");
    auto blender = makeRuntimeBlender(blend);
    require(bool(blender.effect) && makeRuntimeBlender(blend).effect == blender.effect);
    std::vector<sk_sp<SkRuntimeEffect>> parallel(8);
    std::vector<std::thread> threads;
    for (size_t i = 0; i < parallel.size(); ++i) threads.emplace_back([&, i] {
        parallel[i] = makeRuntimeShader(SkString("half4 main(float2 p) { return half4(0,1,0,1); }")).effect;
    });
    for (auto& thread : threads) thread.join();
    for (const auto& effect : parallel) require(effect && effect == parallel.front());
    require(runtimeEffectSources().size() == 4);
    std::vector<RuntimeEffectSource> snapshot;
    std::vector<sk_sp<SkRuntimeEffect>> snapshotEffects;
    snapshotRuntimeEffects(snapshot, snapshotEffects);
    require(snapshot == runtimeEffectSources() && snapshotEffects.size() == snapshot.size());
    require(snapshotEffects[0] == prepared.effect && snapshotEffects[1] == early.effect);
    require(snapshotEffects[2] == blender.effect && snapshotEffects[3] == parallel.front());
    const auto live = runtimeEffectSources();
    std::vector<RuntimeEffectSource> reordered{{true, blend.c_str()}, catalog.front()};
    std::vector<sk_sp<SkRuntimeEffect>> reorderedEffects{blender.effect, prepared.effect};
    installRuntimeEffectSources(reordered, reorderedEffects);
    require(reordered == live);
    require(makeRuntimeShader(source).effect == prepared.effect);
    require(makeRuntimeBlender(blend).effect == blender.effect);
    std::vector<RuntimeEffectSource> evicted;
    std::vector<sk_sp<SkRuntimeEffect>> evictedEffects;
    installRuntimeEffectSources(evicted, evictedEffects);
    require(evicted == live && evictedEffects.size() == live.size());
    require(evictedEffects.front() == prepared.effect);
    std::cout << "PASS: prepared IR reuse, shader/blender identity, errors and concurrent catalog capture\n";
}
