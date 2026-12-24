#pragma once
#include <UIFeedbackGenerator.h>

namespace NXKit {
class UISelectionFeedbackGenerator : public UIFeedbackGenerator {
public:
    UISelectionFeedbackGenerator();
    static std::shared_ptr<UISelectionFeedbackGenerator> feedbackGeneratorForView(const std::shared_ptr<UIView>&);
    void selectionChanged();
    void selectionChangedAtLocation(NXPoint);
};
}
