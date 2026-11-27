#include <UIPinchGestureRecognizer.h>
#include <UITouch.h>
#include <algorithm>
#include <cmath>
#include <stdexcept>
namespace NXKit {
NXFloat UIPinchGestureRecognizer::distance() const {
  if (_touches.size() < 2)
    return 0;
  auto d = _touches[1]->absoluteLocation() - _touches[0]->absoluteLocation();
  return std::hypot(d.x, d.y);
}
void UIPinchGestureRecognizer::setScale(NXFloat value) {
  if (!std::isfinite(value) || value <= 0)
    throw std::invalid_argument("Pinch scale must be finite and positive");
  _scale = value;
  const auto d = distance();
  if (d > 0)
    _baseline = d / value;
}
size_t UIPinchGestureRecognizer::numberOfTouches() const {
  return std::min(size_t(2), _touches.size());
}
NXPoint
UIPinchGestureRecognizer::locationInView(const std::shared_ptr<UIView> &v) {
  NXPoint p{};
  const auto count = numberOfTouches();
  for (size_t i = 0; i < count; ++i)
    p += _touches[i]->locationIn(v);
  return count ? p / float(count) : p;
}
void UIPinchGestureRecognizer::touchesBegan(
    std::vector<std::shared_ptr<UITouch>> changed, std::shared_ptr<UIEvent> e) {
  UIGestureRecognizer::touchesBegan(changed, e);
  for (auto t : changed)
    if (std::find(_touches.begin(), _touches.end(), t) == _touches.end())
      _touches.push_back(t);
  if (_touches.size() >= 2 && _baseline <= 0) {
    _baseline = distance();
    _sampleTime = changed.back()->timestamp();
    _scale = 1;
    _velocity = 0;
  }
}
void UIPinchGestureRecognizer::touchesMoved(
    std::vector<std::shared_ptr<UITouch>> changed, std::shared_ptr<UIEvent> e) {
  UIGestureRecognizer::touchesMoved(changed, e);
  if (_touches.size() < 2 || _baseline <= 0 || changed.empty())
    return;
  const auto next = distance() / _baseline;
  if (!std::isfinite(next) || next <= 0)
    return;
  auto time = changed.back()->timestamp();
  const auto seconds = (time - _sampleTime) / 1000.;
  _velocity = seconds > 0 ? (next - _scale) / seconds : 0;
  _scale = next;
  _sampleTime = time;
  if (state() == UIGestureRecognizerState::possible) {
    if (std::abs(_scale - 1) < .01)
      return;
    setState(UIGestureRecognizerState::began);
  } else if (state() == UIGestureRecognizerState::began)
    setState(UIGestureRecognizerState::changed);
  else if (state() == UIGestureRecognizerState::changed)
    notifyStateChanged();
}
void UIPinchGestureRecognizer::touchesEnded(
    std::vector<std::shared_ptr<UITouch>> changed, std::shared_ptr<UIEvent> e) {
  UIGestureRecognizer::touchesEnded(changed, e);
  const auto lost = std::any_of(changed.begin(), changed.end(), [&](auto t) {
    return std::find(_touches.begin(), _touches.begin() + numberOfTouches(),
                     t) != _touches.begin() + numberOfTouches();
  });
  if (lost) {
    if (state() == UIGestureRecognizerState::began ||
        state() == UIGestureRecognizerState::changed)
      setState(UIGestureRecognizerState::ended);
    else if (state() == UIGestureRecognizerState::possible)
      setState(UIGestureRecognizerState::failed);
  }
  std::erase_if(_touches, [&](auto t) {
    return std::find(changed.begin(), changed.end(), t) != changed.end();
  });
}
void UIPinchGestureRecognizer::touchesCancelled(
    std::vector<std::shared_ptr<UITouch>> changed, std::shared_ptr<UIEvent> e) {
  UIGestureRecognizer::touchesCancelled(changed, e);
  if (state() == UIGestureRecognizerState::began ||
      state() == UIGestureRecognizerState::changed)
    setState(UIGestureRecognizerState::cancelled);
  else if (state() == UIGestureRecognizerState::possible)
    setState(UIGestureRecognizerState::failed);
}
void UIPinchGestureRecognizer::reset() {
  _touches.clear();
  _baseline = 0;
  _velocity = 0;
}
} // namespace NXKit
