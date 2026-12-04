#pragma once
#include <UICollectionLayoutListConfiguration.h>
#include <UICollectionViewLayout.h>
#include <functional>
namespace NXKit {
class NSCollectionLayoutEnvironment {
public:
  explicit NSCollectionLayoutEnvironment(NXSize size) : _size(size) {}
  NXSize effectiveContentSize() const { return _size; }

private:
  NXSize _size;
};
class NSCollectionLayoutSection {
public:
  static std::shared_ptr<NSCollectionLayoutSection>
  list(const UICollectionLayoutListConfiguration &configuration,
       const NSCollectionLayoutEnvironment &) {
    return std::shared_ptr<NSCollectionLayoutSection>(
        new NSCollectionLayoutSection(configuration));
  }
  const UICollectionLayoutListConfiguration &listConfiguration() const {
    return _list;
  }

private:
  explicit NSCollectionLayoutSection(
      UICollectionLayoutListConfiguration configuration)
      : _list(std::move(configuration)) {}
  UICollectionLayoutListConfiguration _list;
};
/** Initial vertical compositional list path, including estimated self-sizing
    and supplementary headers. Arbitrary item/group composition, orthogonal
    scrolling, pinned headers and animated invalidation remain pending. */
class UICollectionViewCompositionalLayout : public UICollectionViewLayout {
public:
  using SectionProvider =
      std::function<std::shared_ptr<NSCollectionLayoutSection>(
          int, const NSCollectionLayoutEnvironment &)>;
  explicit UICollectionViewCompositionalLayout(SectionProvider provider)
      : _provider(std::move(provider)) {}
  static std::shared_ptr<UICollectionViewCompositionalLayout>
  list(const UICollectionLayoutListConfiguration &configuration) {
    return std::make_shared<UICollectionViewCompositionalLayout>(
        [configuration](int, const auto &env) {
          return NSCollectionLayoutSection::list(configuration, env);
        });
  }
  void prepareLayout() override;
  NXSize collectionViewContentSize() const override { return _size; }
  std::vector<UICollectionViewLayoutAttributes>
      layoutAttributesForElementsInRect(NXRect) const override;
  std::optional<UICollectionViewLayoutAttributes>
      layoutAttributesForItemAtIndexPath(IndexPath) const override;
  void configureCell(const std::shared_ptr<UICollectionViewCell> &,
                     IndexPath) override;

private:
  bool fitsViewportWidth() const override { return true; }
  bool enablesDefaultVerticalBounce() const override { return true; }
  SectionProvider _provider;
  NXSize _size;
  std::vector<UICollectionViewLayoutAttributes> _attributes;
  std::vector<UICollectionLayoutListConfiguration> _sections;
};
} // namespace NXKit
