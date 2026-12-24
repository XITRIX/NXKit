#pragma once
#include <UIFeedbackGenerator.h>

namespace NXKit {
class UICanvasFeedbackGenerator : public UIFeedbackGenerator {
public:
    UICanvasFeedbackGenerator();
    static std::shared_ptr<UICanvasFeedbackGenerator> feedbackGeneratorForView(const std::shared_ptr<UIView>&);
    void alignmentOccurredAtLocation(NXPoint);
    void pathCompletedAtLocation(NXPoint);
};
}
