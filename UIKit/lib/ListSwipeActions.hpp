#pragma once
#include <UICollectionLayoutListConfiguration.h>
#include <UICollectionViewCell.h>
namespace NXKit {
void configureListSwipe(const std::shared_ptr<UICollectionViewCell> &,
                        const UICollectionLayoutListConfiguration &, IndexPath,
                        const std::shared_ptr<UICollectionView> &);
} // namespace NXKit
