#pragma once
#include <UIFeedbackGenerator.h>

namespace NXKit {
enum class UINotificationFeedbackType { success, warning, error };
class UINotificationFeedbackGenerator : public UIFeedbackGenerator {
public:
    using FeedbackType = UINotificationFeedbackType;
    UINotificationFeedbackGenerator();
    static std::shared_ptr<UINotificationFeedbackGenerator> feedbackGeneratorForView(const std::shared_ptr<UIView>&);
    void notificationOccurred(FeedbackType);
    void notificationOccurred(FeedbackType, NXPoint location);
};
}
