#include <UIViewAnimationGroup.h>

#include <algorithm>
#include <utility>

namespace NXKit {

UIViewAnimationGroup::UIViewAnimationGroup(UIViewAnimationOptions options, std::optional<std::function<void(bool)>> completion):
    options(options), completion(std::move(completion))
{ }

// Native focus and the keyboard's first layout can block the main thread
// before and between the first two renders. Share one clock across all
// properties, including the second layout pass at the same timestamp.
double UIViewAnimationGroup::KeyboardStart::advance(Timer now) {
    const double gap = now - last;
    if (gap <= 0) return elapsed;
    last = now;
    // Keep long suspensions and explicit completion on wall-clock time.
    elapsed += samples < 2 && gap < 500 ? std::min(gap, 1000.0 / 60) : gap;
    ++samples;
    return elapsed;
}

void UIViewAnimationGroup::animationDidStop(bool finished) {
    _allAnimationsFinished = _allAnimationsFinished && finished;
    queuedAnimations -= 1;
    if (queuedAnimations == 0) {
        auto finalCompletion = std::move(completion);
        completion.reset();
        if (finalCompletion.has_value()) {
            finalCompletion.value()(_allAnimationsFinished);
        }
    }
}

}
