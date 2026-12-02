#pragma once

#include <UIBarMetrics.h>
#include <UIBarPosition.h>
#include <UIImageView.h>
#include <UIOffset.h>
#include <UITextField.h>
#include <array>
#include <map>

namespace NXKit {
class BackdropEffectView;
class GlassContainerView;
class UIButton;
class UISearchBar;
class UISearchController;
class UISegmentedControl;

enum class UISearchBarIcon { search, clear, bookmark, resultsList };
enum class UISearchBarStyle { default_, prominent, minimal };
enum class UIBarStyle { default_ = 0, black = 1, blackOpaque = black, blackTranslucent = 2 };

struct UISearchBarTextRange {
  // Byte offsets into the portable field's UTF-8 string.
  std::size_t location = 0;
  std::size_t length = 0;
};

class UISearchBarDelegate : public UIBarPositioningDelegate {
public:
  ~UISearchBarDelegate() override = default;
  virtual bool searchBarShouldBeginEditing(const std::shared_ptr<UISearchBar> &) {
    return true;
  }
  virtual bool searchBarShouldEndEditing(const std::shared_ptr<UISearchBar> &) {
    return true;
  }
  virtual void
  searchBarTextDidBeginEditing(const std::shared_ptr<UISearchBar> &) {}
  virtual void
  searchBarTextDidEndEditing(const std::shared_ptr<UISearchBar> &) {}
  virtual void searchBarTextDidChange(const std::shared_ptr<UISearchBar> &,
                                      const std::string &) {}
  virtual bool searchBarShouldChangeTextInRange(const std::shared_ptr<UISearchBar> &,
                                               UISearchBarTextRange, const std::string &) {
    return true;
  }
  virtual bool searchBarShouldChangeTextInRanges(const std::shared_ptr<UISearchBar> &,
                                                const std::vector<UISearchBarTextRange> &,
                                                const std::string &);
  virtual void
  searchBarSearchButtonClicked(const std::shared_ptr<UISearchBar> &) {}
  virtual void
  searchBarBookmarkButtonClicked(const std::shared_ptr<UISearchBar> &) {}
  virtual void
  searchBarCancelButtonClicked(const std::shared_ptr<UISearchBar> &) {}
  virtual void
  searchBarResultsListButtonClicked(const std::shared_ptr<UISearchBar> &) {}
  virtual void searchBarSelectedScopeButtonIndexDidChange(const std::shared_ptr<UISearchBar> &, int) {}
};

/** Search field, optional prompt and scope control, and search-specific chrome.
    Text input is provided by NXKit's portable UITextField. */
class UISearchBar : public UIView {
public:
  static std::shared_ptr<UIView> init() { return new_shared<UISearchBar>(); }
  explicit UISearchBar(NXRect frame = {});
  std::weak_ptr<UISearchBarDelegate> delegate;

  std::shared_ptr<UITextField> searchTextField() const { return _textField; }
  std::string text() const { return _textField->text(); }
  void setText(std::string value);
  std::string placeholder() const { return _textField->placeholder(); }
  void setPlaceholder(std::string value);
  const std::string &prompt() const { return _prompt; }
  void setPrompt(std::string value);

  UIBarStyle barStyle() const { return _barStyle; }
  void setBarStyle(UIBarStyle value);
  UIBarPosition barPosition() const;
  UISearchBarStyle searchBarStyle() const { return _searchBarStyle; }
  void setSearchBarStyle(UISearchBarStyle value);
  std::optional<UIColor> barTintColor() const { return _barTintColor; }
  void setBarTintColor(std::optional<UIColor> value);
  bool isTranslucent() const;
  void setTranslucent(bool value);
  UIKeyboardType keyboardType() const { return _textField->keyboardType(); }
  void setKeyboardType(UIKeyboardType type) { _textField->setKeyboardType(type); }
  UITextAutocapitalizationType autocapitalizationType() const { return _textField->autocapitalizationType(); }
  void setAutocapitalizationType(UITextAutocapitalizationType type) { _textField->setAutocapitalizationType(type); }
  UITextAutocorrectionType autocorrectionType() const { return _textField->autocorrectionType(); }
  void setAutocorrectionType(UITextAutocorrectionType type) { _textField->setAutocorrectionType(type); }
  bool isEnabled() const { return _enabled; }
  void setEnabled(bool value);

  bool showsBookmarkButton() const { return _showsBookmark; }
  void setShowsBookmarkButton(bool value);
  bool showsCancelButton() const { return _showsCancel; }
  void setShowsCancelButton(bool value, bool animated = false);
  bool showsSearchResultsButton() const { return _showsResults; }
  void setShowsSearchResultsButton(bool value);
  bool isSearchResultsButtonSelected() const { return _resultsSelected; }
  void setSearchResultsButtonSelected(bool value);

  const std::vector<std::string> &scopeButtonTitles() const { return _scopeTitles; }
  void setScopeButtonTitles(std::vector<std::string> titles);
  int selectedScopeButtonIndex() const;
  void setSelectedScopeButtonIndex(int index);
  bool showsScopeBar() const { return _showsScope; }
  void setShowsScopeBar(bool value, bool animated = false);

  std::shared_ptr<UIImage> backgroundImage() const { return _barImage; }
  void setBackgroundImage(std::shared_ptr<UIImage> image);
  void setBackgroundImage(std::shared_ptr<UIImage> image, UIBarPosition position, UIBarMetrics metrics);
  std::shared_ptr<UIImage> backgroundImageForBarPosition(UIBarPosition position, UIBarMetrics metrics) const;
  std::shared_ptr<UIImage> scopeBarBackgroundImage() const { return _scopeImage; }
  void setScopeBarBackgroundImage(std::shared_ptr<UIImage> image);
  void setSearchFieldBackgroundImage(std::shared_ptr<UIImage> image, UIControlState state);
  std::shared_ptr<UIImage> searchFieldBackgroundImageForState(UIControlState state) const;
  void setImage(std::shared_ptr<UIImage> image, UISearchBarIcon icon, UIControlState state);
  std::shared_ptr<UIImage> imageForSearchBarIcon(UISearchBarIcon icon, UIControlState state) const;
  void setScopeBarButtonBackgroundImage(std::shared_ptr<UIImage> image, UIControlState state);
  std::shared_ptr<UIImage> scopeBarButtonBackgroundImageForState(UIControlState state) const;
  void setScopeBarButtonDividerImage(std::shared_ptr<UIImage> image, UIControlState left, UIControlState right);
  std::shared_ptr<UIImage> scopeBarButtonDividerImageForLeftSegmentState(UIControlState left, UIControlState right) const;
  void setScopeBarButtonTitleTextAttributes(std::optional<UITextAttributes> attributes, UIControlState state);
  std::optional<UITextAttributes> scopeBarButtonTitleTextAttributesForState(UIControlState state) const;

  UIOffset searchFieldBackgroundPositionAdjustment() const { return _fieldOffset; }
  void setSearchFieldBackgroundPositionAdjustment(UIOffset adjustment);
  UIOffset searchTextPositionAdjustment() const { return _textOffset; }
  void setSearchTextPositionAdjustment(UIOffset adjustment);
  UIOffset positionAdjustmentForSearchBarIcon(UISearchBarIcon icon) const;
  void setPositionAdjustment(UIOffset adjustment, UISearchBarIcon icon);

  bool canBecomeFirstResponder() const override {
    return _enabled && _textField->canBecomeFirstResponder();
  }
  bool isFirstResponder() const { return _textField->isFirstResponder(); }
  bool becomeFirstResponder() override;
  bool resignFirstResponder() override;
  void layoutSubviews() override;
  void tintColorDidChange() override;
  NXSize sizeThatFits(NXSize) override;
  bool applyXMLAttribute(const std::string &, const std::string &) override;

private:
  friend class UISearchController;
  class SearchTextField;
  class IconView;
  void setCancelPresentation(bool value, bool animated);
  void setScopePresentation(bool value, bool animated);
  void updatePresentation(bool animated);
  std::shared_ptr<UIImage> effectiveBarBackground() const;

  std::weak_ptr<UISearchController> _controller;
  std::shared_ptr<GlassContainerView> _glass;
  std::shared_ptr<UIControl> _background;
  std::shared_ptr<BackdropEffectView> _fieldGlass;
  std::shared_ptr<UIImageView> _barBackground, _fieldBackground, _scopeBackground;
  std::shared_ptr<UILabel> _promptLabel;
  std::shared_ptr<UITextField> _textField;
  std::array<std::shared_ptr<IconView>, 4> _icons;
  std::shared_ptr<IconView> _cancelGlyph;
  std::shared_ptr<UIControl> _clear, _bookmark, _results;
  std::shared_ptr<UIButton> _cancel;
  std::shared_ptr<UISegmentedControl> _scope;
  std::string _prompt;
  std::vector<std::string> _scopeTitles;
  std::shared_ptr<UIImage> _barImage, _scopeImage;
  std::map<std::pair<UIBarPosition, UIBarMetrics>, std::shared_ptr<UIImage>> _barImages;
  std::map<UIControlState, std::shared_ptr<UIImage>> _fieldImages;
  std::map<std::pair<UISearchBarIcon, UIControlState>, std::shared_ptr<UIImage>> _iconImages;
  std::map<UISearchBarIcon, UIOffset> _iconOffsets;
  UIOffset _fieldOffset, _textOffset;
  UIBarStyle _barStyle = UIBarStyle::default_;
  UISearchBarStyle _searchBarStyle = UISearchBarStyle::default_;
  std::optional<UIColor> _barTintColor;
  std::optional<bool> _translucent;
  bool _enabled = true, _showsBookmark = false, _showsCancel = false;
  bool _showsResults = false, _resultsSelected = false, _showsScope = false;
};
} // namespace NXKit
