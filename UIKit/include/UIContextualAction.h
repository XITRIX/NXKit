#pragma once
#include <UIImage.h>
#include <UIView.h>
#include <functional>
#include <optional>
#include <stdexcept>
#include <string>
namespace NXKit {
enum class UIContextualActionStyle { normal, destructive };
class UIContextualAction
    : public std::enable_shared_from_this<UIContextualAction> {
public:
  using Style = UIContextualActionStyle;
  using Handler =
      std::function<void(std::shared_ptr<UIContextualAction>,
                         std::shared_ptr<UIView>, std::function<void(bool)>)>;
  static std::shared_ptr<UIContextualAction>
  contextualActionWithStyle(Style style, std::optional<std::string> title,
                            Handler handler) {
    return std::make_shared<UIContextualAction>(style, std::move(title),
                                                std::move(handler));
  }
  UIContextualAction(UIContextualActionStyle style,
                     std::optional<std::string> title, Handler handler)
      : _style(style), _title(std::move(title)), _handler(std::move(handler)) {
    if (!_handler)
      throw std::invalid_argument("Contextual action needs a handler");
  }
  UIContextualActionStyle style() const { return _style; }
  const Handler &handler() const { return _handler; }
  void setTitle(std::optional<std::string> title) { _title = std::move(title); }
  const std::optional<std::string> &title() const { return _title; }
  void setImage(std::shared_ptr<UIImage> image) { _image = std::move(image); }
  std::shared_ptr<UIImage> image() const { return _image; }
  void setBackgroundColor(std::optional<UIColor> value) { _background = value; }
  UIColor backgroundColor() const {
    return _background.value_or(_style == UIContextualActionStyle::destructive
                                    ? UIColor::systemRed
                                    : UIColor::systemGray);
  }
  void perform(const std::shared_ptr<UIView> &source,
               std::function<void(bool)> completion) {
    _handler(shared_from_this(), source, std::move(completion));
  }

private:
  UIContextualActionStyle _style;
  std::optional<std::string> _title;
  Handler _handler;
  std::shared_ptr<UIImage> _image;
  std::optional<UIColor> _background;
};
using UIContextualActionHandler = UIContextualAction::Handler;
} // namespace NXKit
