#pragma once

#include <UIView.h>
#include <memory>
#include <optional>

namespace NXKit {

class CADisplayLink;

enum class UIActivityIndicatorViewStyle {
  whiteLarge = 0,
  white = 1,
  gray = 2,
  medium = 100,
  large = 101,
};

class UIActivityIndicatorView : public UIView {
public:
  static std::shared_ptr<UIView> init() {
    return new_shared<UIActivityIndicatorView>();
  }

  UIActivityIndicatorView();
  explicit UIActivityIndicatorView(NXRect frame);
  explicit UIActivityIndicatorView(UIActivityIndicatorViewStyle style);
  ~UIActivityIndicatorView() override;

  UIActivityIndicatorViewStyle activityIndicatorViewStyle() const { return _style; }
  void setActivityIndicatorViewStyle(UIActivityIndicatorViewStyle style);

  // Retain the original NXKit property names for existing callers.
  UIActivityIndicatorViewStyle style() const { return activityIndicatorViewStyle(); }
  void setStyle(UIActivityIndicatorViewStyle style) { setActivityIndicatorViewStyle(style); }

  bool hidesWhenStopped() const { return _hidesWhenStopped; }
  void setHidesWhenStopped(bool value);
  UIColor color() const;
  void setColor(std::optional<UIColor> color);

  void startAnimating();
  void stopAnimating();
  bool isAnimating() const { return _animating; }

  NXSize intrinsicContentSize() const;
  NXSize sizeThatFits(NXSize) override;
  bool applyXMLAttribute(const std::string &name, const std::string &value) override;

  void didMoveToSuperview() override;

private:
  void updateDisplayLink();

  UIActivityIndicatorViewStyle _style = UIActivityIndicatorViewStyle::medium;
  std::optional<UIColor> _color;
  bool _hidesWhenStopped = true;
  bool _animating = false;
  std::unique_ptr<CADisplayLink> _displayLink;
};

} // namespace NXKit
