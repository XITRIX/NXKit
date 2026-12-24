#pragma once
#include <Geometry.h>
#include <UIInteraction.h>
#include <optional>

namespace NXKit {
namespace Internal { struct FeedbackBackend; enum class FeedbackKind; enum class FeedbackEvent; }

// View factories attach the generator as an interaction. Locations are in
// that view's coordinates. Constructors without a view retain legacy behavior.
class UIFeedbackGenerator : public UIInteraction {
public:
    ~UIFeedbackGenerator() override = 0;
    UIFeedbackGenerator(const UIFeedbackGenerator&) = delete;
    UIFeedbackGenerator& operator=(const UIFeedbackGenerator&) = delete;
    void prepare();
    std::weak_ptr<UIView> view() const override { return _view; }
    void willMoveToView(const std::shared_ptr<UIView>&) override;
    void didMoveToView(const std::shared_ptr<UIView>&) override;

protected:
    explicit UIFeedbackGenerator(Internal::FeedbackKind kind, int style = 0);
    void emit(Internal::FeedbackEvent, std::optional<NXPoint> = {}, std::optional<NXFloat> = {});

private:
    friend class FeedbackGeneratorTestHarness;
    std::weak_ptr<UIView> _view;
    Internal::FeedbackKind _kind;
    int _style;
    bool _attached = false;
    std::unique_ptr<Internal::FeedbackBackend> _backend;
};
}
