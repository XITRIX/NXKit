#pragma once

#include <UIView.h>
#include <UIFont.h>
#include <CATextLayer.h>
#include <NSAttributedString.h>
#include <NSLineBreakMode.h>
#include <NSLineBreakStrategy.h>
#include <include/core/SkTypeface.h>

namespace NXKit {

class UILabel: public UIView {
public:
    static std::shared_ptr<UIView> init() { return new_shared<UILabel>(); }
    UILabel();
    void setFont(const std::shared_ptr<UIFont>& font) {
        if(!font)throw std::invalid_argument("UILabel font cannot be null");
        setFontSize(font->pointSize());setFontWeight(font->weight());
    }
    std::shared_ptr<UIFont> font() const {return UIFont::systemFontOfSize(_fontSize,_fontWeight);}

    void draw() override;

    void setText(const std::string& text);
    [[nodiscard]] std::string text() const { return _text; }
    void setAttributedText(std::optional<NSAttributedString> text);
    [[nodiscard]] const std::optional<NSAttributedString>& attributedText() const {return _attributedText;}
    void setNumberOfLines(int value);
    [[nodiscard]] int numberOfLines() const {return _numberOfLines;}
    void setLineBreakMode(NSLineBreakMode value);
    [[nodiscard]] NSLineBreakMode lineBreakMode() const {return _lineBreakMode;}

    void setLineBreakStrategy(NSLineBreakStrategy value);
    NSLineBreakStrategy lineBreakStrategy() const {return _lineBreakStrategy;}
    void setTextColor(const UIColor& textColor);
    [[nodiscard]] UIColor textColor() const { return _textColor; }

    void setFontSize(NXFloat fontSize);
    [[nodiscard]] NXFloat fontSize() const { return _fontSize; }

    void setTextAlignment(NSTextAlignment textAlignment);
    [[nodiscard]] NSTextAlignment textAlignment() const { return _textAlignment; }

    void setFontWeight(NXFloat fontWeight);
    [[nodiscard]] NXFloat fontWeight() const { return _fontWeight; }

    void setScaleModifier(NXFloat scaleModifier);

    NXSize sizeThatFits(NXSize size) override;
    void traitCollectionDidChange(std::shared_ptr<UITraitCollection> previousTraitCollection) override;

    bool applyXMLAttribute(const std::string& name, const std::string& value) override;
private:
    friend class UITextField;
    NSLineBreakStrategy _lineBreakStrategy=NSLineBreakStrategy::standard;
    int _numberOfLines = 1;
    NSLineBreakMode _lineBreakMode=NSLineBreakMode::byTruncatingTail;
    std::optional<NSAttributedString> _attributedText;
    NXFloat _fontSize = 17;
    NXFloat _fontWeight = SkFontStyle::kNormal_Weight;
    NSTextAlignment _textAlignment = NSTextAlignment::left;
    std::string _text = "";
    UIColor _textColor = UIColor::label;

    sk_sp<SkUnicode> unicode;
    std::unique_ptr<skia::textlayout::Paragraph> paragraph;
    NXFloat _ascender = 0;
    NXFloat _lineHeight = 0;
    bool _paragraphDirty=true;
    NXFloat _paragraphWidth=-1;

    void updateParagraph(NXFloat availableWidth);
};

}
