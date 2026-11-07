#pragma once
#include <UIBackgroundConfiguration.h>
#include <UISymbolContentTransition.h>
#include <NSAttributedString.h>
#include <NSLineBreakMode.h>
#include <UIImageSymbolConfiguration.h>
#include <functional>
#include <optional>
#include <string>

namespace NXKit {
class UIButton;
class UIImage;
using UIConfigurationTextAttributesTransformer=std::function<UITextAttributes(const UITextAttributes&)>;
enum class UIButtonConfigurationSize { medium=0, small=1, mini=2, large=3 };
enum class UIButtonConfigurationTitleAlignment { automatic=0, leading=1, center=2, trailing=3 };
enum class UIButtonConfigurationCornerStyle { fixed=-1, dynamic=0, small=1, medium=2, large=3, capsule=4 };
enum class UIButtonConfigurationMacIdiomStyle { automatic=0, bordered=1, borderless=2, borderlessTinted=3 };
enum class UIButtonConfigurationIndicator { automatic=0, none=1, popup=2 };

/** Modern UIButton configuration with value-copy semantics. The label's text,
    layout and visual properties are authoritative while installed on a button.
    FactoryStyle and metric helpers are portable
    extensions; Objective-C object properties become C++ optional values. */
class UIButtonConfiguration {
public:
    enum class FactoryStyle { plain,tinted,gray,filled,borderless,bordered,borderedTinted,
        borderedProminent,glass,prominentGlass,clearGlass,prominentClearGlass };
#define NXKIT_BUTTON_FACTORY(name) static UIButtonConfiguration name##ButtonConfiguration();
    NXKIT_BUTTON_FACTORY(plain) NXKIT_BUTTON_FACTORY(tinted) NXKIT_BUTTON_FACTORY(gray)
    NXKIT_BUTTON_FACTORY(filled) NXKIT_BUTTON_FACTORY(borderless) NXKIT_BUTTON_FACTORY(bordered)
    NXKIT_BUTTON_FACTORY(borderedTinted) NXKIT_BUTTON_FACTORY(borderedProminent)
    NXKIT_BUTTON_FACTORY(glass) NXKIT_BUTTON_FACTORY(prominentGlass)
    NXKIT_BUTTON_FACTORY(clearGlass) NXKIT_BUTTON_FACTORY(prominentClearGlass)
#undef NXKIT_BUTTON_FACTORY
    UIButtonConfiguration updatedConfigurationForButton(const UIButton& button) const;
    FactoryStyle factoryStyle() const {return _style;}
    UIBackgroundConfiguration& background() {return _background;}
    const UIBackgroundConfiguration& background() const {return _background;}
    void setBackground(UIBackgroundConfiguration value) {_background=std::move(value);}
    UIButtonConfigurationCornerStyle cornerStyle() const {return _cornerStyle;}
    void setCornerStyle(UIButtonConfigurationCornerStyle value);
    UIButtonConfigurationSize buttonSize() const {return _buttonSize;}
    void setButtonSize(UIButtonConfigurationSize value);
    UIButtonConfigurationMacIdiomStyle macIdiomStyle() const {return _macIdiomStyle;}
    void setMacIdiomStyle(UIButtonConfigurationMacIdiomStyle value);
    std::optional<UIColor> baseForegroundColor() const {return _baseForegroundColor;}
    void setBaseForegroundColor(std::optional<UIColor> value) {_baseForegroundColor=std::move(value);_resolvedForegroundColor.reset();}
    /** Portable rendering extension. State resolution keeps the public base
        color unchanged so updated configurations retain automatic defaults. */
    std::optional<UIColor> resolvedForegroundColor() const {return _resolvedForegroundColor;}
    std::optional<UIColor> baseBackgroundColor() const {return _baseBackgroundColor;}
    void setBaseBackgroundColor(std::optional<UIColor> value) {_baseBackgroundColor=std::move(value);}
    std::shared_ptr<UIImage> image() const {return _image;}
    void setImage(std::shared_ptr<UIImage> value) {_image=std::move(value);}
    const UIConfigurationColorTransformer& imageColorTransformer() const {return _imageColorTransformer;}
    void setImageColorTransformer(UIConfigurationColorTransformer value) {_imageColorTransformer=std::move(value);}
    std::optional<UIImageSymbolConfiguration> preferredSymbolConfigurationForImage() const {return _symbolConfiguration;}
    void setPreferredSymbolConfigurationForImage(std::optional<UIImageSymbolConfiguration> value) {_symbolConfiguration=std::move(value);}
    std::optional<UISymbolContentTransition> symbolContentTransition() const {return _symbolContentTransition;}
    void setSymbolContentTransition(std::optional<UISymbolContentTransition> value) {_symbolContentTransition=std::move(value);}
    bool showsActivityIndicator() const {return _showsActivityIndicator;}
    void setShowsActivityIndicator(bool value) {_showsActivityIndicator=value;}
    const UIConfigurationColorTransformer& activityIndicatorColorTransformer() const {return _activityIndicatorColorTransformer;}
    void setActivityIndicatorColorTransformer(UIConfigurationColorTransformer value) {_activityIndicatorColorTransformer=std::move(value);}
    const std::optional<std::string>& title() const {return _title;}
    void setTitle(std::optional<std::string> value) {_title=std::move(value);_attributedTitle=_title?std::optional(NSAttributedString(*_title)):std::nullopt;}
    const std::optional<NSAttributedString>& attributedTitle() const {return _attributedTitle;}
    void setAttributedTitle(std::optional<NSAttributedString> value) {_attributedTitle=std::move(value);_title=_attributedTitle?std::optional(_attributedTitle->string()):std::nullopt;}
    const UIConfigurationTextAttributesTransformer& titleTextAttributesTransformer() const {return _titleTransformer;}
    void setTitleTextAttributesTransformer(UIConfigurationTextAttributesTransformer value) {_titleTransformer=std::move(value);}
    NSLineBreakMode titleLineBreakMode() const {return _titleLineBreakMode;}
    void setTitleLineBreakMode(NSLineBreakMode value);
    const std::optional<std::string>& subtitle() const {return _subtitle;}
    void setSubtitle(std::optional<std::string> value) {_subtitle=std::move(value);_attributedSubtitle=_subtitle?std::optional(NSAttributedString(*_subtitle)):std::nullopt;}
    const std::optional<NSAttributedString>& attributedSubtitle() const {return _attributedSubtitle;}
    void setAttributedSubtitle(std::optional<NSAttributedString> value) {_attributedSubtitle=std::move(value);_subtitle=_attributedSubtitle?std::optional(_attributedSubtitle->string()):std::nullopt;}
    const UIConfigurationTextAttributesTransformer& subtitleTextAttributesTransformer() const {return _subtitleTransformer;}
    void setSubtitleTextAttributesTransformer(UIConfigurationTextAttributesTransformer value) {_subtitleTransformer=std::move(value);}
    NSLineBreakMode subtitleLineBreakMode() const {return _subtitleLineBreakMode;}
    void setSubtitleLineBreakMode(NSLineBreakMode value);
    UIButtonConfigurationIndicator indicator() const {return _indicator;}
    void setIndicator(UIButtonConfigurationIndicator value);
    const UIConfigurationColorTransformer& indicatorColorTransformer() const {return _indicatorColorTransformer;}
    void setIndicatorColorTransformer(UIConfigurationColorTransformer value) {_indicatorColorTransformer=std::move(value);}
    NSDirectionalEdgeInsets contentInsets() const;
    void setContentInsets(NSDirectionalEdgeInsets value);
    void setDefaultContentInsets() {_contentInsets.reset();}
    bool hasCustomContentInsets() const {return _contentInsets.has_value();}
    NSDirectionalRectEdge imagePlacement() const {return _imagePlacement;}
    void setImagePlacement(NSDirectionalRectEdge value);
    NXFloat imagePadding() const {return _imagePadding;}
    void setImagePadding(NXFloat value);
    NXFloat titlePadding() const {return _titlePadding;}
    void setTitlePadding(NXFloat value);
    UIButtonConfigurationTitleAlignment titleAlignment() const {return _titleAlignment;}
    void setTitleAlignment(UIButtonConfigurationTitleAlignment value);
    bool automaticallyUpdateForSelection() const {return _automaticallyUpdateForSelection;}
    void setAutomaticallyUpdateForSelection(bool value) {_automaticallyUpdateForSelection=value;}
    NXFloat titleFontSize() const;
    NXFloat subtitleFontSize() const;
    NXFloat titleFontWeight() const;
    bool isGlass() const;
private:
    friend class UIButton;
    explicit UIButtonConfiguration(FactoryStyle style);
    FactoryStyle _style;
    UIBackgroundConfiguration _background=UIBackgroundConfiguration::clearConfiguration();
    UIButtonConfigurationCornerStyle _cornerStyle=UIButtonConfigurationCornerStyle::dynamic;
    UIButtonConfigurationSize _buttonSize=UIButtonConfigurationSize::medium;
    UIButtonConfigurationMacIdiomStyle _macIdiomStyle=UIButtonConfigurationMacIdiomStyle::automatic;
    std::optional<UIColor> _baseForegroundColor,_baseBackgroundColor;
    std::optional<UIColor> _resolvedForegroundColor;
    std::shared_ptr<UIImage> _image;
    std::optional<UIImageSymbolConfiguration> _symbolConfiguration;
    UIConfigurationColorTransformer _imageColorTransformer,_activityIndicatorColorTransformer,_indicatorColorTransformer;
    std::optional<UISymbolContentTransition> _symbolContentTransition;
    bool _showsActivityIndicator=false;
    std::optional<std::string> _title,_subtitle;
    std::optional<NSAttributedString> _attributedTitle,_attributedSubtitle;
    UIConfigurationTextAttributesTransformer _titleTransformer,_subtitleTransformer;
    NSLineBreakMode _titleLineBreakMode=NSLineBreakMode::byWordWrapping,_subtitleLineBreakMode=NSLineBreakMode::byWordWrapping;
    UIButtonConfigurationIndicator _indicator=UIButtonConfigurationIndicator::automatic;
    std::optional<NSDirectionalEdgeInsets> _contentInsets;
    NSDirectionalRectEdge _imagePlacement=NSDirectionalRectEdge::leading;
    NXFloat _imagePadding=0,_titlePadding=1;
    UIButtonConfigurationTitleAlignment _titleAlignment=UIButtonConfigurationTitleAlignment::automatic;
    bool _automaticallyUpdateForSelection=true;
};
}
