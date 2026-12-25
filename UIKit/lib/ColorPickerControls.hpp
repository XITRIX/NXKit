#pragma once
#include "ColorPicker.hpp"
#include <UIControl.h>
#include <UITouch.h>
#include <include/core/SkBitmap.h>
#include <include/core/SkBlurTypes.h>
#include <include/core/SkCanvas.h>
#include <include/core/SkImage.h>
#include <include/core/SkMaskFilter.h>
#include <include/core/SkPathBuilder.h>
#include <include/core/SkRRect.h>

namespace NXKit::Internal::Picker {
class PaintLayer final : public CALayer {
public:
  using Painter = std::function<void(SkCanvas &, NXSize)>;
  explicit PaintLayer(Painter painter) : paint(std::move(painter)) {}
  explicit PaintLayer(PaintLayer *layer) : CALayer(layer), paint(layer->paint) {}
  std::shared_ptr<CALayer> copy() override { return new_shared<PaintLayer>(this); }
  void draw(SkCanvas *c) override {
    if (bounds().width() > 0 && bounds().height() > 0)
      paint(*c, bounds().size);
  }

private:
  Painter paint;
};
inline std::shared_ptr<UIView> artwork(PaintLayer::Painter painter) {
  auto v = new_shared<UIView>(NXRect{}, new_shared<PaintLayer>(std::move(painter)));
  v->setUserInteractionEnabled(false);
  return v;
}
class Surface final : public UIControl {
public:
  using Change = std::function<void(NXPoint, NXSize, bool)>;
  Surface(PaintLayer::Painter painter, Change onChange)
      : art(artwork(std::move(painter))), change(std::move(onChange)) {
    addSubview(art);
  }
  void layoutSubviews() override {
    UIControl::layoutSubviews();
    art->setFrame(bounds());
  }
  void invalidate() { art->layer()->setNeedsDisplay(); }
  // A vertical color drag must win over the sheet dismissal pan.
  bool requiresExclusiveTouchTracking() const override { return true; }
  bool beginTracking(const std::shared_ptr<UITouch> &t, const std::shared_ptr<UIEvent> &) override {
    if (bounds().width() <= 0 || bounds().height() <= 0)
      return false;
    active = true;
    update(t, true);
    return true;
  }
  bool continueTracking(const std::shared_ptr<UITouch> &t,
                        const std::shared_ptr<UIEvent> &) override {
    update(t, true);
    return active;
  }
  void endTracking(const std::shared_ptr<UITouch> &t, const std::shared_ptr<UIEvent> &) override {
    update(t, false);
  }
  void cancelTracking(const std::shared_ptr<UIEvent> &event = nullptr) override {
    if (active) {
      active = false;
      if (onCancel)
        onCancel();
      else
        change(last, bounds().size, false);
    }
    UIControl::cancelTracking(event);
  }
  std::function<void()> onCancel;

private:
  void update(const std::shared_ptr<UITouch> &t, bool continuous) {
    if (!active)
      return;
    if (t)
      last = t->locationIn(shared_from_this());
    active = continuous;
    change(last, bounds().size, continuous);
  }
  NXPoint last{};
  bool active = false;
  std::shared_ptr<UIView> art;
  Change change;
};

inline SkPaint paint(SkColor color) {
  SkPaint p;
  p.setColor(color);
  p.setAntiAlias(true);
  return p;
}
inline void outline(SkCanvas &c, SkRect rect, float radius, float width = 3) {
  SkPaint p = paint(0x50000000);
  p.setStyle(SkPaint::kStroke_Style);
  p.setStrokeWidth(width);
  p.setMaskFilter(SkMaskFilter::MakeBlur(kNormal_SkBlurStyle, 2));
  c.drawRoundRect(rect.makeOffset(0, 1), radius, radius, p);
  p.setMaskFilter(nullptr);
  p.setColor(SK_ColorWHITE);
  c.drawRoundRect(rect, radius, radius, p);
}
inline void ring(SkCanvas &c, float x, float y, float radius) {
  outline(c, SkRect::MakeLTRB(x - radius, y - radius, x + radius, y + radius), radius);
}
inline void clip(SkCanvas &c, NXSize s, float radius) {
  c.clipRRect(SkRRect::MakeRectXY(SkRect::MakeWH(s.width, s.height), radius, radius), true);
}
inline void preview(SkCanvas &c, NXSize s, unsigned color, float radius) {
  SkAutoCanvasRestore save(&c, true);
  clip(c, s, radius);
  c.drawPaint(paint(SK_ColorWHITE));
  c.drawPath(SkPathBuilder().moveTo(0, 0).lineTo(s.width, 0).lineTo(0, s.height).close().detach(),
             paint(SK_ColorBLACK));
  c.drawPaint(paint(color));
}
inline void drawGrid(SkCanvas &c, NXSize s, unsigned rgb) {
  SkAutoCanvasRestore save(&c, true);
  clip(c, s, 18);
  SkPaint p;
  const float w = s.width / columns, h = s.height / rows;
  SkRect selection = SkRect::MakeEmpty();
  for (int i = 0; i < rows * columns; i++) {
    auto rect = SkRect::MakeXYWH(w * (i % columns), h * (i / columns), w, h);
    p.setColor(grid[i] | 0xff000000);
    c.drawRect(rect, p);
    if (grid[i] == rgb)
      selection = rect;
  }
  if (!selection.isEmpty())
    outline(c, selection, 2, 2.6f);
}
inline void drawSpectrum(SkCanvas &c, NXSize s, sk_sp<SkImage> &image,
                         std::optional<std::array<float, 2>> point, unsigned color) {
  if (!image) {
    // One texel per half-channel step. Sampling and interaction share the
    // same transfer functions, independent of screen size and scale.
    SkBitmap pixels;
    constexpr int width = 1025, height = 1537;
    if (!pixels.tryAllocN32Pixels(width, height))
      return;
    for (int y = 0; y < height; y++)
      for (int x = 0; x < width; x++)
        *pixels.getAddr32(x, y) = SkPreMultiplyColor(
            0xff000000 | spectrum(float(x) / (width - 1), float(y) / (height - 1)));
    pixels.setImmutable();
    image = SkImages::RasterFromBitmap(pixels);
  }
  SkAutoCanvasRestore save(&c, true);
  clip(c, s, 18);
  c.drawImageRect(
      image, SkRect::MakeWH(s.width, s.height), SkSamplingOptions(SkFilterMode::kLinear), nullptr);
  if (point) {
    auto x = s.width * point->at(0), y = s.height * point->at(1);
    c.drawCircle(x, y, 13, paint(SK_ColorWHITE));
    c.drawCircle(x, y, 13, paint(color));
    ring(c, x, y, 13);
  }
}
inline void drawTrack(SkCanvas &c, NXSize s, const sk_sp<SkImage> &gradient, bool checker) {
  if (checker) {
    SkPaint p;
    // Stretching the track reveals more checks at the same pitch.
    constexpr float side = 12;
    const auto top = (s.height - 3 * side) / 2;
    for (int y = 0; y < 3; y++)
      for (int x = 0; x * side < s.width; x++) {
        p.setColor((x + y) % 2 ? 0x08ffffff : 0xffd7d7d7);
        c.drawRect(SkRect::MakeXYWH(x * side, top + y * side, side, side), p);
      }
  }
  c.drawImageRect(gradient,
                  SkRect::MakeWH(s.width, s.height),
                  SkSamplingOptions(SkFilterMode::kLinear),
                  nullptr);
}
template <typename Color> sk_sp<SkImage> gradient(Color color) {
  SkBitmap pixels;
  pixels.allocN32Pixels(256, 1);
  for (int x = 0; x < 256; x++)
    *pixels.getAddr32(x, 0) = SkPreMultiplyColor(color(x));
  pixels.setImmutable();
  return SkImages::RasterFromBitmap(pixels);
}

class SampleImage {
public:
  bool capture(const std::shared_ptr<UIView> &source, float scale) {
    auto s = source->bounds().size;
    if (!pixels.tryAllocN32Pixels(int(std::ceil(s.width * scale)),
                                  int(std::ceil(s.height * scale))))
      return false;
    SkCanvas canvas(pixels);
    canvas.clear(SK_ColorWHITE);
    canvas.scale(scale, scale);
    canvas.translate(-source->frame().minX(), -source->frame().minY());
    source->layer()->skiaRender(&canvas);
    pixels.setImmutable();
    image = SkImages::RasterFromBitmap(pixels);
    return image != nullptr;
  }
  unsigned sample(NXPoint point, NXSize size) {
    x = std::clamp(int(point.x * pixels.width() / size.width), 0, pixels.width() - 1);
    y = std::clamp(int(point.y * pixels.height() / size.height), 0, pixels.height() - 1);
    return pixels.getColor(x, y);
  }
  void draw(SkCanvas &c, NXSize size) {
    c.drawImageRect(image, SkRect::MakeWH(size.width, size.height), SkSamplingOptions(), nullptr);
    float cx = (x + .5f) * size.width / pixels.width(),
          cy = (y + .5f) * size.height / pixels.height();
    const float lens = 68;
    auto rect = SkRect::MakeLTRB(cx - lens, cy - lens, cx + lens, cy + lens);
    c.save();
    c.clipRRect(SkRRect::MakeOval(rect), true);
    c.translate(cx, cy);
    c.scale(9, 9);
    c.drawImage(image, -x - .5f, -y - .5f);
    auto p = paint(0x50000000);
    p.setStrokeWidth(.1f);
    for (float i = -7.5; i < 8; i++) {
      c.drawLine(i, -8, i, 8, p);
      c.drawLine(-8, i, 8, i, p);
    }
    p.setStyle(SkPaint::kStroke_Style);
    p.setColor(SK_ColorWHITE);
    c.drawRect(SkRect::MakeXYWH(-.5f, -.5f, 1, 1), p);
    c.restore();
    auto border = paint(pixels.getColor(x, y));
    border.setStyle(SkPaint::kStroke_Style);
    border.setStrokeWidth(12);
    c.drawCircle(cx, cy, lens - 6, border);
    ring(c, cx, cy, lens);
  }

private:
  int x = 0, y = 0;
  SkBitmap pixels;
  sk_sp<SkImage> image;
};
} // namespace NXKit::Internal::Picker
