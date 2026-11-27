#pragma once
#include <UIColor.h>
#include <UIFont.h>
#include <UIImage.h>
#include <optional>
namespace NXKit {
/** Text/image subset used by standard list cells. Attributed content,
    secondary text, and state-specific configuration remain pending. */
struct UIListContentConfiguration {
  struct TextProperties {
    std::shared_ptr<UIFont> font = UIFont::systemFontOfSize(17);
    UIColor color = UIColor::label;
  };
  static UIListContentConfiguration cell() { return {}; }
  static UIListContentConfiguration header() {
    auto result = cell();
    result._isHeader = true;
    result.textProperties.font =
        UIFont::systemFontOfSize(17, UIFontWeightSemibold);
    result.textProperties.color = UIColor::secondaryLabel;
    return result;
  }
  std::optional<std::string> text;
  std::shared_ptr<UIImage> image;
  TextProperties textProperties;

private:
  friend class UICollectionViewListCell;
  bool _isHeader = false;
};
} // namespace NXKit
