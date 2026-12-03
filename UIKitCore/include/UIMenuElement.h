#pragma once
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <utility>
namespace NXKit {
class UIImage;
enum class UIMenuElementAttributes:std::uint32_t { none=0,disabled=1,destructive=2,hidden=4,keepsMenuPresented=8 };
constexpr UIMenuElementAttributes operator|(UIMenuElementAttributes a,UIMenuElementAttributes b){return UIMenuElementAttributes(std::uint32_t(a)|std::uint32_t(b));}
constexpr UIMenuElementAttributes operator&(UIMenuElementAttributes a,UIMenuElementAttributes b){return UIMenuElementAttributes(std::uint32_t(a)&std::uint32_t(b));}
enum class UIMenuElementState { off,on,mixed };
enum class UIMenuElementImageVisibility { automatic, visible, hidden };

class UIMenuElement {
public:
    using ImageVisibility = UIMenuElementImageVisibility;
    using HighlightStateUpdateHandler = std::function<void(UIMenuElement&, bool)>;

    virtual ~UIMenuElement()=default;
    const std::string& title() const{return _title;}
    void setTitle(std::string title){_title=std::move(title);}
    std::shared_ptr<UIImage> image() const{return _image;}
    void setImage(std::shared_ptr<UIImage> image){_image=std::move(image);}
    [[nodiscard]] const std::optional<std::string>& subtitle() const { return _subtitle; }
    void setSubtitle(std::optional<std::string> subtitle) { _subtitle = std::move(subtitle); }
    [[nodiscard]] ImageVisibility preferredImageVisibility() const { return _imageVisibility; }
    void setPreferredImageVisibility(ImageVisibility visibility) { _imageVisibility = visibility; }
    [[nodiscard]] const HighlightStateUpdateHandler& highlightStateUpdateHandler() const { return _highlightHandler; }
    void setHighlightStateUpdateHandler(HighlightStateUpdateHandler handler) { _highlightHandler = std::move(handler); }
    [[nodiscard]] const std::optional<std::string>& accessibilityIdentifier() const { return _accessibilityIdentifier; }
    void setAccessibilityIdentifier(std::optional<std::string> identifier) { _accessibilityIdentifier = std::move(identifier); }
protected:
    explicit UIMenuElement(std::string title={}):_title(std::move(title)){}
private:
    std::string _title;
    std::shared_ptr<UIImage> _image;
    std::optional<std::string> _subtitle;
    std::optional<std::string> _accessibilityIdentifier;
    ImageVisibility _imageVisibility = ImageVisibility::automatic;
    HighlightStateUpdateHandler _highlightHandler;
};
}
