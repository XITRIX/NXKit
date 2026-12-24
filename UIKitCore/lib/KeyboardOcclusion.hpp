#pragma once
#include <Geometry.h>
#include <functional>
#include <memory>

namespace NXKit::Internal {
// Optional platform signal in window points. Releasing the token unsubscribes.
using KeyboardChange = std::function<void(NXFloat bottomOverlap, double duration)>;
#ifdef PLATFORM_IOS
std::shared_ptr<void> observeKeyboard(KeyboardChange, bool interactive = false);
void reportKeyboardDrag(void* nativeWindow, NXFloat overlap);
#else
inline std::shared_ptr<void> observeKeyboard(KeyboardChange, bool = false) { return {}; }
#endif
}
