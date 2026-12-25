#pragma once

#include <UIViewAnimationOptions.h>
#include <Timer.h>
#include <optional>
#include <functional>

namespace NXKit {
namespace Internal { class PresentationViewAccess; }

class UIViewAnimationGroup {
public:
    std::optional<std::function<void(bool)>> completion;
    int queuedAnimations = 0;
    UIViewAnimationOptions options;

    UIViewAnimationGroup(UIViewAnimationOptions options, std::optional<std::function<void(bool)>> completion);

    void animationDidStop(bool finished);

private:
    friend class Internal::PresentationViewAccess;
    friend class CABasicAnimation;
    friend class UICollectionView;
    // A collection commits many properties between display ticks. Start
    // them on a common rendered frame, independent of layout duration.
    bool _synchronizeFirstFrame = false;
    std::optional<Timer> _firstFrame;
    struct KeyboardStart {
        Timer last;
        double elapsed = 0;
        int samples = 0;
        double advance(Timer now);
    };
    std::optional<KeyboardStart> _keyboardStart;
    bool _allAnimationsFinished = true;
};

}
