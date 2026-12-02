#include <UILabel.h>
#include "TextRendering.hpp"
#include <tools/IBTools.h>
#include <include/core/SkBitmap.h>
#include <modules/skparagraph/include/TextShadow.h>
#include <modules/skunicode/include/SkUnicode_icu.h>
#include <cmath>
#include <stdexcept>
#include <vector>
#include <limits>
#include <algorithm>
#include <string_view>

using namespace NXKit;
using namespace skia::textlayout;

namespace {

struct ParagraphMetrics {
    NXFloat width = 0;
    NXFloat height = 0;
    size_t lines = 0;
    size_t textEnd = 0;
    bool truncated = false;
    NXFloat layoutWidth=0;
};

ParagraphMetrics measureParagraph(const std::unique_ptr<Paragraph>& paragraph, NXFloat width, NXFloat lineHeight,
                                  bool singleLineClip=false,bool optimize=false,
                                  std::string_view text={},SkUnicode* unicode=nullptr) {
    paragraph->layout(singleLineClip?std::numeric_limits<NXFloat>::max()/1024:width);

    NXFloat layoutWidth=width;
    if(optimize&&!singleLineClip&&!paragraph->didExceedMaxLines()) {
        std::vector<LineMetrics> initial;paragraph->getLineMetrics(initial);
        // Push out a short last line without changing the line count or
        // truncating any text. Explicit line breaks are excluded by callers.
        // Narrowing must not turn a legal word boundary into SkParagraph's
        // emergency character wrap. Use Unicode line opportunities rather than
        // ASCII spaces so punctuation and CJK retain their normal semantics.
        std::vector<size_t> breaks;
        const auto utf16=SkUnicode::convertUtf8ToUtf16(text.data(),int(text.size()));
        if(unicode) if(auto iterator=unicode->makeBreakIterator(SkUnicode::BreakType::kLines);
                        iterator&&iterator->setText(utf16.data(),int(utf16.size()))) {
            for(iterator->first();!iterator->isDone();iterator->next())
                breaks.push_back(size_t(iterator->current()));
        }
        auto legalBreaks=[&](const std::vector<LineMetrics>& lines) {
            if(breaks.empty())return false;
            for(size_t i=0;i+1<lines.size();++i)
                if(!std::binary_search(breaks.begin(),breaks.end(),lines[i].fEndIncludingNewline))return false;
            return true;
        };
        if(initial.size()==2&&legalBreaks(initial)) {
            NXFloat low=0,high=width;
            for(int i=0;i<12;++i) {
                auto candidate=(low+high)/2;paragraph->layout(candidate);
                std::vector<LineMetrics> lines;paragraph->getLineMetrics(lines);
                if(paragraph->didExceedMaxLines()||lines.size()>initial.size()||!legalBreaks(lines))low=candidate;
                else high=candidate;
            }
            layoutWidth=std::min(width,high+.01f);paragraph->layout(layoutWidth);
        }
    }
    ParagraphMetrics result;result.layoutWidth=layoutWidth;
    result.width = std::max<NXFloat>(0, paragraph->getLongestLine());
    if(singleLineClip)result.width=std::min(result.width,width);
    // Font-wide fTop/fBottom include extrema of unrelated glyphs. UIKit
    // centers the typographic line box, not that font bounding rectangle.
    std::vector<LineMetrics> lines;
    paragraph->getLineMetrics(lines);
    result.lines = lines.size();
    if (!lines.empty()) result.textEnd = lines.back().fEndIndex;
    result.truncated = paragraph->didExceedMaxLines();
    result.height = lineHeight > 0 ? lineHeight * result.lines : paragraph->getHeight();
    return result;
}

std::vector<NXFloat> paragraphOffsets(Paragraph& paragraph,const std::optional<NSAttributedString>& attributed) {
    std::vector<LineMetrics> lines;paragraph.getLineMetrics(lines);std::vector<NXFloat> offsets(lines.size());NXFloat gap=0;
    if(!attributed)return offsets;
    const auto& text=attributed->string();
    // SkParagraph exposes UTF-16 line indices. Public attributed ranges use
    // UTF-8 bytes, so a direct index loses gaps after non-ASCII paragraphs.
    std::vector<size_t> byteIndices;
    if(!SkUnicode::extractUtfConversionMapping(SkSpan<const char>(text.data(),text.size()),
        [&](size_t byte){byteIndices.push_back(byte);},[](size_t){}))return offsets;
    for(size_t i=0;i<lines.size();++i){offsets[i]=gap;if(i+1==lines.size())break;const auto index=lines[i].fEndIncludingNewline;const auto end=index<byteIndices.size()?byteIndices[index]:text.size();if(end&&text[end-1]=='\n')gap+=attributed->attributesAtByteIndex(end-1).paragraphSpacing.value_or(0);}
    return offsets;
}

int scaledBitmapDimension(NXFloat logicalDimension, NXFloat scale) {
    return std::max(1, static_cast<int>(std::ceil(std::max<NXFloat>(0, logicalDimension) * scale)));
}

}

UILabel::UILabel(): UIView() {
    unicode = SkUnicodes::ICU::Make();
}

void UILabel::setText(const std::string& text) {
    if (_text == text && !_attributedText) return;
    _text = text;
    _attributedText.reset();
    _paragraphDirty=true;
    setNeedsDisplay();
    invalidateIntrinsicContentSize();
}

void UILabel::setAttributedText(std::optional<NSAttributedString> text) {
    if(_attributedText==text && (text || _text.empty()))return;
    _attributedText=std::move(text);
    _text=_attributedText?_attributedText->string():std::string{};
    _paragraphDirty=true;
    setNeedsDisplay();
    invalidateIntrinsicContentSize();
}

void UILabel::setNumberOfLines(int value) {
    if(value<0)throw std::invalid_argument("UILabel numberOfLines must be nonnegative");
    if(_numberOfLines==value)return;
    _numberOfLines=value;
    _paragraphDirty=true;
    setNeedsDisplay();
    invalidateIntrinsicContentSize();
}

void UILabel::setLineBreakMode(NSLineBreakMode value) {
    if(int(value)<0||int(value)>5)throw std::invalid_argument("UILabel lineBreakMode");
    if(_lineBreakMode==value)return;
    _lineBreakMode=value;
    _paragraphDirty=true;
    setNeedsDisplay();
    invalidateIntrinsicContentSize();
}

void UILabel::setLineBreakStrategy(NSLineBreakStrategy value) {
    if(value!=NSLineBreakStrategy::none&&value!=NSLineBreakStrategy::standard&&value!=NSLineBreakStrategy::pushOut)throw std::invalid_argument("Unsupported line-break strategy");
    if(_lineBreakStrategy==value)return;_lineBreakStrategy=value;setNeedsDisplay();invalidateIntrinsicContentSize();
}

void UILabel::setTextColor(const UIColor& textColor) {
    if (_textColor == textColor) return;
    _textColor = textColor;
    _paragraphDirty=true;
    setNeedsDisplay();
    setNeedsLayout();
}

void UILabel::setFontSize(NXFloat fontSize) {
    if (!std::isfinite(fontSize) || fontSize <= 0)
        throw std::invalid_argument("UILabel font size must be finite and positive");
    if (_fontSize == fontSize) return;
    _fontSize = fontSize;
    _paragraphDirty=true;
    setNeedsDisplay();
    invalidateIntrinsicContentSize();
}

void UILabel::setTextAlignment(NSTextAlignment textAlignment) {
    if (_textAlignment == textAlignment) return;
    _textAlignment = textAlignment;
    _paragraphDirty=true;
    setNeedsDisplay();
    setNeedsLayout();
}

void UILabel::setFontWeight(NXFloat fontWeight) {
    if (!std::isfinite(fontWeight))
        throw std::invalid_argument("UILabel font weight must be finite");
    if (_fontWeight == fontWeight) return;
    _fontWeight = fontWeight;
    _paragraphDirty=true;
    setNeedsDisplay();
    invalidateIntrinsicContentSize();
}

void UILabel::setScaleModifier(NXFloat scaleModifier) {
    if (layer()->scaleModifier() == scaleModifier) return;
    layer()->setScaleModifier(scaleModifier);
    setNeedsDisplay();
}

NXSize UILabel::sizeThatFits(NXSize size) {
    if (_text.empty()) return {};
    const auto width = std::max<NXFloat>(0, size.width);
    const bool clipping = _lineBreakMode == NSLineBreakMode::byClipping;
    const bool balances = !_attributedText && _lineBreakStrategy != NSLineBreakStrategy::none &&
                          _text.find('\n') == std::string::npos && _numberOfLines != 1;
    updateParagraph(width);
    auto metrics = measureParagraph(paragraph, width, _lineHeight, clipping, balances, _text, unicode.get());

    const auto offsets=paragraphOffsets(*paragraph,_attributedText);if(!offsets.empty())metrics.height+=offsets.back();
    const auto traits = traitCollection();
    const auto scale = traits ? std::max<NXFloat>(1, traits->displayScale()) : 1;
    const auto roundUp = [scale](NXFloat value) { return std::ceil(value * scale) / scale; };
    // Balancing has already found a usable line width. Keep that width when
    // it includes space that isn't counted in the longest visible line.
    const auto minimumWidth = metrics.layoutWidth < width ? metrics.layoutWidth : 0.f;
    auto fittedWidth = roundUp(std::max(metrics.width, minimumWidth));
    if (fittedWidth < metrics.layoutWidth && !clipping &&
        _lineBreakMode != NSLineBreakMode::byTruncatingHead && _lineBreakMode != NSLineBreakMode::byTruncatingMiddle) {
        // The longest visible line can omit advances that SkParagraph used
        // for its break and ellipsis decisions. Fit the actual line layout.
        const auto preservesLayout = [&](NXFloat trialWidth) {
            const auto trial = measureParagraph(paragraph, trialWidth, _lineHeight, false, balances, _text, unicode.get());
            return trial.lines == metrics.lines && trial.textEnd == metrics.textEnd &&
                   trial.truncated == metrics.truncated;
        };
        if (!preservesLayout(fittedWidth)) {
            const auto paddedWidth = (std::ceil(metrics.width * scale) + 1) / scale;
            fittedWidth = paddedWidth < metrics.layoutWidth && preservesLayout(paddedWidth)
                ? paddedWidth : roundUp(metrics.layoutWidth);
        }
    }
    return {fittedWidth, roundUp(metrics.height)};
}

void UILabel::traitCollectionDidChange(std::shared_ptr<UITraitCollection> previousTraitCollection) {
    UIView::traitCollectionDidChange(previousTraitCollection);
    if (!previousTraitCollection || !traitCollection() || previousTraitCollection->displayScale() != traitCollection()->displayScale())
        invalidateIntrinsicContentSize();
    _paragraphDirty=true;
    setNeedsDisplay();
}

void UILabel::draw() {

    SkBitmap bitmap;
    NXFloat scale;
    NXSize size;
    const auto traits=traitCollection();
    const auto displayScale=traits?traits->displayScale():SkiaCtx::main()?SkiaCtx::main()->getScaleFactor():1;
    if (contentMode() == UIViewContentMode::redraw) {
        scale = displayScale * layer()->presentationOrSelf()->scaleModifier();
        size = layer()->presentationOrSelf()->bounds().size;
    } else {
        scale = displayScale * layer()->scaleModifier();
        size = bounds().size;
    }
    updateParagraph(size.width);
    const auto bitmapWidth = scaledBitmapDimension(size.width, scale);
    const auto bitmapHeight = scaledBitmapDimension(size.height, scale);
#if defined(PLATFORM_SWITCH)
    // Dawn's GLES compatibility path has a portable RGBA8 upload format,
    // while Skia's native N32 color type is BGRA on this target.
    const auto bitmapInfo = SkImageInfo::Make(bitmapWidth, bitmapHeight,
                                              kRGBA_8888_SkColorType,
                                              kPremul_SkAlphaType);
#else
    const auto bitmapInfo = SkImageInfo::MakeN32Premul(bitmapWidth, bitmapHeight);
#endif
    bitmap.allocPixels(bitmapInfo);
    bitmap.eraseColor(SK_ColorTRANSPARENT);
#ifdef __APPLE__
    const SkSurfaceProps textProps(0, kUnknown_SkPixelGeometry, 0, 1);
#else
    const SkSurfaceProps textProps;
#endif
    SkCanvas canvas(bitmap, textProps);

    canvas.scale(scale, scale);
    auto metrics = measureParagraph(paragraph, size.width, _lineHeight,_lineBreakMode==NSLineBreakMode::byClipping,
                                    !_attributedText&&_lineBreakStrategy!=NSLineBreakStrategy::none&&_text.find('\n')==std::string::npos&&_numberOfLines!=1,_text,unicode.get());
    // UILabel rounds its typographic block, centered origin and baselines to
    // display pixels independently. SkParagraph instead rounds baselines to
    // whole points, which is visibly different on Retina displays.
    const auto offsets=paragraphOffsets(*paragraph,_attributedText);if(!offsets.empty())metrics.height+=offsets.back();
    const auto layoutScale = std::max<NXFloat>(1, displayScale);
    const auto blockHeight = std::ceil(metrics.height * layoutScale) / layoutScale;
    // An undersized frame clips overflow at the bottom, keeping its first
    // line visible instead of centering the overflowing block off the top.
    const auto yOffset = std::max(0.f, std::round((size.height - blockHeight) * scale / 2) / scale);
    std::vector<SkScalar> baselines;
    if (_lineHeight > 0) for (size_t i=0; i<metrics.lines; ++i)
        baselines.push_back(std::round((_ascender+i*_lineHeight) * scale) / scale);

    NXFloat xOffset=0;
    if(_textAlignment==NSTextAlignment::center)xOffset=(size.width-metrics.layoutWidth)/2;
    else if(_textAlignment==NSTextAlignment::right)xOffset=size.width-metrics.layoutWidth;
    if(_lineBreakMode==NSLineBreakMode::byClipping) {
        if(_textAlignment==NSTextAlignment::center)xOffset=(size.width-paragraph->getLongestLine())/2;
        else if(_textAlignment==NSTextAlignment::right)xOffset=size.width-paragraph->getLongestLine();
    }
    if(_attributedText) {
        if(offsets.empty()||offsets.back()==0)paragraph->paint(&canvas,xOffset,yOffset);
        else {std::vector<LineMetrics> lines;paragraph->getLineMetrics(lines);for(size_t i=0;i<lines.size();++i){const auto top=i==0?0:lines[i].fBaseline-lines[i].fAscent;const auto bottom=i+1==lines.size()?paragraph->getHeight():lines[i+1].fBaseline-lines[i+1].fAscent;canvas.save();canvas.translate(xOffset,yOffset+offsets[i]);canvas.clipRect(SkRect::MakeLTRB(0,top,size.width,bottom));paragraph->paint(&canvas,0,0);canvas.restore();}}
    }
    else Internal::paintPlainText(*paragraph, &canvas, xOffset, yOffset, _textColor.raw(), baselines);

    layer()->setContents(new_shared<CGImage>(bitmap.asImage()));
    layer()->setContentsScale(scale);
}

void UILabel::updateParagraph(NXFloat availableWidth) {
    const bool widthDependent=_lineBreakMode==NSLineBreakMode::byTruncatingHead||_lineBreakMode==NSLineBreakMode::byTruncatingMiddle;
    if(paragraph&&!_paragraphDirty&&(!widthDependent||_paragraphWidth==availableWidth))return;
    const auto skiaContext=SkiaCtx::main();
    const auto traits=traitCollection();
    auto resolved=[&](const UIColor& color){return color.resolvedColorWithTraitCollection(traits).raw();};
    SkFontStyle fontStyle(static_cast<int>(std::clamp(_fontWeight,0.f,1000.f)),SkFontStyle::kNormal_Width,SkFontStyle::kUpright_Slant);
    TextStyle baseStyle;
    SkPaint foreground;
    foreground.setAntiAlias(true);
    foreground.setColor(resolved(_textColor));
    baseStyle.setForegroundPaint(foreground);
    baseStyle.setFontSize(_fontSize);
    baseStyle.setFontStyle(fontStyle);
#ifdef __APPLE__
    baseStyle.setFontHinting(SkFontHinting::kNone);
#endif
    auto fontCollection=Internal::plainTextFonts(skiaContext,fontStyle,_fontSize,baseStyle);
    auto attributedFonts=sk_make_sp<TypefaceFontProvider>();
    if(_attributedText) {
        if(auto face=baseStyle.refTypeface()) {
            const SkString alias("NXKit.Label.Default");
            attributedFonts->registerTypeface(face,alias);
            baseStyle.setFontFamilies({alias});
        }
        fontCollection->setAssetFontManager(attributedFonts);
    }
    _ascender=_lineHeight=0;
    if(auto face=baseStyle.refTypeface()) {
        SkFontMetrics metrics;
        SkFont(face,_fontSize).getMetrics(&metrics);
        // The centered line box includes the font's leading. Split it around
        // the glyphs so fonts with a line gap do not draw against its top.
        _ascender=-metrics.fAscent+metrics.fLeading/2;
        _lineHeight=metrics.fDescent-metrics.fAscent+metrics.fLeading;
    }
    ParagraphStyle paragraphStyle;
    paragraphStyle.setApplyRoundingHack(false);
    paragraphStyle.setTextStyle(baseStyle);
    if(_lineHeight>0 && !_attributedText) {
        StrutStyle strut;
        strut.setFontFamilies(baseStyle.getFontFamilies());
        strut.setFontStyle(fontStyle);
        strut.setFontSize(_fontSize);
        strut.setStrutEnabled(true);
        strut.setForceStrutHeight(true);
        paragraphStyle.setStrutStyle(strut);
    }
    if(_attributedText)_lineHeight=0;
    switch(_textAlignment) {
        case NSTextAlignment::left:paragraphStyle.setTextAlign(TextAlign::kLeft);break;
        case NSTextAlignment::right:paragraphStyle.setTextAlign(TextAlign::kRight);break;
        case NSTextAlignment::center:paragraphStyle.setTextAlign(TextAlign::kCenter);break;
        case NSTextAlignment::justified:paragraphStyle.setTextAlign(TextAlign::kJustify);break;
        case NSTextAlignment::natural:paragraphStyle.setTextAlign(TextAlign::kStart);break;
    }
    if(_lineBreakMode==NSLineBreakMode::byClipping)paragraphStyle.setTextAlign(TextAlign::kLeft);
    const bool wrapping=_lineBreakMode==NSLineBreakMode::byWordWrapping||_lineBreakMode==NSLineBreakMode::byCharWrapping;
    const auto maxLines=_numberOfLines>0?size_t(_numberOfLines):std::numeric_limits<size_t>::max();
    paragraphStyle.setMaxLines(maxLines);
    if(_lineBreakMode==NSLineBreakMode::byTruncatingTail&&_numberOfLines>0)paragraphStyle.setEllipsis(SkString("…"));

    auto attributed=_attributedText.value_or(NSAttributedString(_text));
    auto styleForAttributes=[&](const UITextAttributes& attributes){
        auto style=baseStyle;
        const auto pointSize=attributes.fontSize.value_or(_fontSize);
        const auto weight=attributes.fontWeight.value_or(_fontWeight);
        const SkFontStyle runFont(int(std::clamp(weight,0.f,1000.f)),SkFontStyle::kNormal_Width,SkFontStyle::kUpright_Slant);
        style.setFontSize(pointSize);
        style.setFontStyle(runFont);
        if(attributes.fontSize||attributes.fontWeight) {
            if(auto face=skiaContext->getDefaultTypeface(runFont,pointSize)) {
                style.setTypeface(face);
                if(_attributedText) {
                    const SkString alias(("NXKit.Label."+std::to_string(weight)+"."+std::to_string(pointSize)).c_str());
                    attributedFonts->registerTypeface(face,alias);
                    style.setFontFamilies({alias});
                }
            }
        }
        if(attributes.kern)style.setLetterSpacing(*attributes.kern);
        if(attributes.baselineOffset)style.setBaselineShift(-*attributes.baselineOffset);
        SkPaint paint=foreground;
        if(attributes.foregroundColor)paint.setColor(resolved(*attributes.foregroundColor));
        style.setForegroundPaint(paint);
        if(attributes.backgroundColor){SkPaint background;background.setColor(resolved(*attributes.backgroundColor));style.setBackgroundPaint(background);}
        if (const auto& shadow = attributes.shadow) {
            style.addShadow(TextShadow(resolved(shadow->color), SkPoint::Make(shadow->offset.x, shadow->offset.y),
                                       shadow->blurRadius));
        }
        int decoration=0;
        if(attributes.underline.value_or(false))decoration|=int(TextDecoration::kUnderline);
        if(attributes.strikethrough.value_or(false))decoration|=int(TextDecoration::kLineThrough);
        style.setDecoration(static_cast<TextDecoration>(decoration));
        style.setDecorationColor(paint.getColor());
        return style;
    };
    auto build=[&](const NSAttributedString& text,const ParagraphStyle& para,bool charWrap){
        auto builder=ParagraphBuilder::make(para,fontCollection,unicode);
        for(const auto& run:text.resolvedRuns()) {
            builder->pushStyle(styleForAttributes(run.attributes));
            const auto segment=text.string().substr(run.location,run.length);
            if(charWrap) {
                auto boundaries=unicode->makeBreakIterator(SkUnicode::BreakType::kGraphemes);
                if(boundaries && boundaries->setText(segment.data(),int(segment.size()))) {
                    auto start=boundaries->first();
                    for(auto end=boundaries->next();!boundaries->isDone();end=boundaries->next()) {
                        builder->addText(segment.substr(size_t(start),size_t(end-start)).c_str());
                        if(size_t(end)<segment.size())builder->addText("\xE2\x80\x8B");
                        start=end;
                    }
                } else builder->addText(segment.c_str());
            } else builder->addText(segment.c_str());
            builder->pop();
        }
        return builder->Build();
    };
    // Head/middle truncation uses ICU grapheme boundaries. Rebuild only a
    // logarithmic number of candidates, preserving each surviving run's style.
    if((_lineBreakMode==NSLineBreakMode::byTruncatingHead||_lineBreakMode==NSLineBreakMode::byTruncatingMiddle)
        && std::isfinite(availableWidth) && availableWidth>=0) {
        auto unboundedStyle=paragraphStyle;
        unboundedStyle.setMaxLines(1);
        auto full=build(attributed,unboundedStyle,false);
        full->layout(std::numeric_limits<NXFloat>::max()/1024);
        if(full->getMaxIntrinsicWidth()>availableWidth) {
            std::vector<size_t> boundaries{0};
            auto iterator=unicode->makeBreakIterator(SkUnicode::BreakType::kGraphemes);
            if(iterator&&iterator->setText(_text.data(),int(_text.size()))) {
                iterator->first();
                for(auto end=iterator->next();!iterator->isDone();end=iterator->next())boundaries.push_back(size_t(end));
            }
            if(boundaries.back()!=_text.size())boundaries.push_back(_text.size());
            const auto count=boundaries.size()-1;
            auto candidate=[&](size_t keep){
                const size_t leading=_lineBreakMode==NSLineBreakMode::byTruncatingMiddle?(keep+1)/2:0;
                const size_t trailing=keep-leading;
                const auto prefix=boundaries[leading],suffix=boundaries[count-trailing];
                NSAttributedString result(_text.substr(0,prefix)+"…"+_text.substr(suffix));
                for(const auto& run:attributed.resolvedRuns()) {
                    if(run.location<prefix)result.addAttributes(run.attributes,run.location,std::min(run.length,prefix-run.location));
                    const auto begin=std::max(run.location,suffix),end=run.location+run.length;
                    if(begin<end)result.addAttributes(run.attributes,prefix+3+begin-suffix,end-begin);
                }
                if(!_text.empty())result.addAttributes(attributed.attributesAtByteIndex(prefix?_text.size()>prefix?prefix-1:0:suffix<_text.size()?suffix:0),prefix,3);
                return result;
            };
            size_t low=0,high=count;
            while(low<high){const auto middle=(low+high+1)/2;auto trial=build(candidate(middle),unboundedStyle,false);
                trial->layout(std::numeric_limits<NXFloat>::max()/1024);
                if(trial->getMaxIntrinsicWidth()<=availableWidth)low=middle;else high=middle-1;}
            attributed=candidate(low);
        }
    }
    if(!wrapping && _lineBreakMode!=NSLineBreakMode::byTruncatingTail)paragraphStyle.setMaxLines(1);
    paragraph=build(attributed,paragraphStyle,_lineBreakMode==NSLineBreakMode::byCharWrapping);
    _paragraphDirty=false;
    _paragraphWidth=availableWidth;
}

bool UILabel::applyXMLAttribute(const std::string& name, const std::string& value) {
    if (UIView::applyXMLAttribute(name, value)) return true;

    REGISTER_XIB_ATTRIBUTE(text, valueToString, setText)
    REGISTER_XIB_ATTRIBUTE(textColor, valueToColor, setTextColor)
    REGISTER_XIB_ATTRIBUTE(fontSize, valueToFloat, setFontSize)
    REGISTER_XIB_ATTRIBUTE(fontWeight, valueToFloat, setFontWeight)
    if(name=="numberOfLines") {
        size_t consumed=0;
        const auto lines=std::stoi(value,&consumed);
        if(consumed!=value.size())throw std::invalid_argument("UILabel numberOfLines");
        setNumberOfLines(lines);
        return true;
    }
    REGISTER_XIB_ATTRIBUTE(textAlignment, valueToTextAlignment, setTextAlignment)

//    if (name == "font") {
//        auto fontPath = valueToPath(value);
//        if (!fontPath.has_value()) return false;
//        setFont(new_shared<UIFont>(fontPath.value(), this->font()->pointSize));
//        return true;
//    }

    return false;
}
