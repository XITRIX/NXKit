#pragma once
#include <UIFeedbackGenerator.h>

namespace NXKit {
enum class UIImpactFeedbackStyle { light, medium, heavy, soft, rigid };
class UIImpactFeedbackGenerator : public UIFeedbackGenerator {
public:
    using FeedbackStyle = UIImpactFeedbackStyle;
    explicit UIImpactFeedbackGenerator(FeedbackStyle style = FeedbackStyle::medium);
    static std::shared_ptr<UIImpactFeedbackGenerator> initWithStyle(FeedbackStyle);
    static std::shared_ptr<UIImpactFeedbackGenerator> feedbackGeneratorForView(const std::shared_ptr<UIView>&);
    static std::shared_ptr<UIImpactFeedbackGenerator> feedbackGeneratorWithStyle(FeedbackStyle, const std::shared_ptr<UIView>&);
    void impactOccurred();
    void impactOccurredAtLocation(NXPoint);
    void impactOccurredWithIntensity(NXFloat);
    void impactOccurredWithIntensity(NXFloat, NXPoint location);
};
}
