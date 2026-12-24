#pragma once

#include <NSTextAlignment.h>
#include <UITextInput.h>
#include <UIFont.h>
#include <UIScrollView.h>

#include <memory>
#include <string>

namespace NXKit {

struct UITextViewState;

class UITextView;
class UITextViewDelegate {
public:
    virtual void textViewDidChangeSelection(const std::shared_ptr<UITextView>&) {}
    virtual ~UITextViewDelegate()=default;virtual void textViewDidChange(const std::shared_ptr<UITextView>&){}virtual void textViewDidBeginEditing(const std::shared_ptr<UITextView>&){}virtual void textViewDidEndEditing(const std::shared_ptr<UITextView>&){};
};
class UITextView: public UIScrollView, public UITextInput {
public:
    static std::shared_ptr<UIView> init() { return new_shared<UITextView>(); }

    explicit UITextView(NXRect frame = NXRect());
    ~UITextView() override;
    bool point(NXPoint p, UIEvent* event) override {
        return UIScrollView::point(p,event) || hitsSelectionHandle(p);
    }

    std::weak_ptr<UITextViewDelegate> delegate;
    void setEditable(bool);bool isEditable()const;
    bool canBecomeFirstResponder()const override;
    bool becomeFirstResponder()override;bool resignFirstResponder()override;
    void insertReturn() override { if (!enablesReturnKeyAutomatically() || hasText()) insertText("\n"); }
    void setFont(const std::shared_ptr<UIFont>& value){if(!value)throw std::invalid_argument("Null text-view font");setFontSize(value->pointSize());setFontWeight(value->weight());}
    std::shared_ptr<UIFont> font()const{return UIFont::systemFontOfSize(fontSize(),fontWeight());}
    void setText(const std::string& text);
    [[nodiscard]] std::string text() const;

    void setTextColor(const UIColor& textColor);
    [[nodiscard]] UIColor textColor() const;

    void setFontSize(NXFloat fontSize);
    [[nodiscard]] NXFloat fontSize() const;

    void setFontWeight(NXFloat fontWeight);
    [[nodiscard]] NXFloat fontWeight() const;

    void setTextAlignment(NSTextAlignment textAlignment);
    [[nodiscard]] NSTextAlignment textAlignment() const;

    void setTextContainerInset(UIEdgeInsets textContainerInset);
    [[nodiscard]] UIEdgeInsets textContainerInset() const;

    void setHorizontalScrollEnabled(bool horizontalScrollEnabled);
    [[nodiscard]] bool isHorizontalScrollEnabled() const;

    bool canBecomeFocused() override;
    NXSize sizeThatFits(NXSize size) override;
    void layoutSubviews() override;
    void setContentOffset(NXPoint offset, bool animated) override;
    void traitCollectionDidChange(
        std::shared_ptr<UITraitCollection> previousTraitCollection
    ) override;

    bool applyXMLAttribute(const std::string& name, const std::string& value) override;

private:
    std::unique_ptr<UITextViewState> _textViewState;

    void invalidateTextLayout();
    void updateTextLayout();
    void updateVisibleTiles();
    bool acceptsEdits() const override { return isEditable(); }
    void inputChanged(bool committed, bool selection) override;
    Internal::TextGeometry textGeometry() override;
    void interactionDidBecomeUnavailable() override {
        UIScrollView::interactionDidBecomeUnavailable();
        resignFirstResponder();
    }
    void updateCaret();
};

}
