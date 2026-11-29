#pragma once
#include <UIImageView.h>
#include <UITextField.h>
#include <UIView.h>

namespace NXKit {
class BackdropEffectView;
class GlassContainerView;
class UIButton;
class UISearchBar;
class UISearchBarDelegate {
public:
  virtual ~UISearchBarDelegate() = default;
  virtual void
  searchBarTextDidBeginEditing(const std::shared_ptr<UISearchBar> &) {}
  virtual void
  searchBarTextDidEndEditing(const std::shared_ptr<UISearchBar> &) {}
  virtual void searchBarTextDidChange(const std::shared_ptr<UISearchBar> &,
                                      const std::string &) {}
  virtual void
  searchBarSearchButtonClicked(const std::shared_ptr<UISearchBar> &) {}
  virtual void
  searchBarCancelButtonClicked(const std::shared_ptr<UISearchBar> &) {}
};
/** Initial standard search bar. A UITextField supplies portable input; UIKit
    owns its capsule, symbols, clear/cancel presentation and default metrics. */
class UISearchBar : public UIView {
public:
  static std::shared_ptr<UIView> init() { return new_shared<UISearchBar>(); }
  UISearchBar();
  std::weak_ptr<UISearchBarDelegate> delegate;
  std::shared_ptr<UITextField> searchTextField() const { return _textField; }
  std::string text() const { return _textField->text(); }
  void setText(std::string value);
  std::string placeholder() const { return _textField->placeholder(); }
  void setPlaceholder(std::string value);
  bool showsCancelButton() const { return _showsCancel; }
  void setShowsCancelButton(bool value, bool animated = false) {
    _showsCancel = value;
    setNeedsLayout();
  }
  bool becomeFirstResponder() override {
    return _textField->becomeFirstResponder();
  }
  bool resignFirstResponder() override {
    return _textField->resignFirstResponder();
  }
  void layoutSubviews() override;
  NXSize sizeThatFits(NXSize) override;
  bool applyXMLAttribute(const std::string &, const std::string &) override;

private:
  std::shared_ptr<GlassContainerView> _glass;
  std::shared_ptr<UIControl> _background;
  std::shared_ptr<BackdropEffectView> _activeBackground;
  std::shared_ptr<UITextField> _textField;
  std::shared_ptr<UIImageView> _magnifier;
  std::shared_ptr<UIControl> _clear;
  std::shared_ptr<UIButton> _cancel;
  bool _showsCancel = false;
};
} // namespace NXKit
