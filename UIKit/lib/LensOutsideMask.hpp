#pragma once

#include "LayerCornerGeometry.hpp"
#include <LensView.h>
#include <include/core/SkCanvas.h>
#include <include/core/SkPaint.h>
#include <include/core/SkPathBuilder.h>

namespace NXKit::Internal {

// The ordinary row and the lens share a stationary container. Include the
// lens's presentation geometry and elastic transform so both content rows
// meet at the visible aperture throughout a drag.
inline SkMatrix lensToContainer(const std::shared_ptr<LensView> &lens) {
  const auto layer = lens->layer()->presentationOrSelf();
  const auto size = layer->bounds().size;
  const auto position = layer->position(), anchor = layer->anchorPoint();
  auto matrix = CATransform3DMakeTranslation(position.x, position.y, 0)
      .concat(layer->transform()).toSkM44().asM33();
  matrix.preTranslate(-size.width * anchor.x, -size.height * anchor.y);
  matrix.preConcat(NXTransform3DMakeAffineTransform(lens->interactionTransform()).toSkM44().asM33());
  return matrix;
}

class LensOutsideMask final : public CALayer {
public:
  explicit LensOutsideMask(const std::shared_ptr<LensView> &lens) : _lens(lens) {}
  explicit LensOutsideMask(LensOutsideMask *model) : CALayer(model), _lens(model->_lens) {}
  std::shared_ptr<CALayer> copy() override { return new_shared<LensOutsideMask>(this); }

  void draw(SkCanvas *canvas) override {
    SkPathBuilder path;
    path.setFillType(SkPathFillType::kEvenOdd);
    path.addRect(SkRect::MakeWH(bounds().width(), bounds().height()));
    if (const auto lens = _lens.lock(); lens && !lens->isHidden()) {
      const auto layer = lens->layer()->presentationOrSelf();
      auto matrix = lensToContainer(lens);
      matrix.postTranslate(-bounds().minX(), -bounds().minY());
      const auto silhouette = layerCornerPath(layer->bounds().size, layer->cornerRadius(), layer->cornerCurve());
      path.addPath(silhouette.makeTransform(matrix));
    }
    SkPaint paint;
    paint.setColor(SK_ColorWHITE);
    paint.setAntiAlias(true);
    canvas->drawPath(path.detach(), paint);
  }

private:
  std::weak_ptr<LensView> _lens;
};

} // namespace NXKit::Internal
