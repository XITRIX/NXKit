#pragma once

#include <UIView.h>
#include <UIShadowProperties.h>
#include <functional>
#include <optional>
#include <utility>

namespace NXKit {
class BackdropEffectView;
class UITouch;
enum class UITouchPhase;

/** NXKit extension for a resting selection/knob that becomes a clear lens.
    This is not a public Apple UIKit API. The caller owns position and size.
    Add selected content to contentView(), or supply a full underlying row with
    setLiftedContentView(). The lifted lens refracts that source near its edges
    before clipping the finished output to its capsule.
    Normal content and selection routing
    belong to the containing control. Elastic motion is opt-in and uses a
    measured portable approximation; it does not claim exact UIKit physics. */
class LensView : public UIView {
public:
  enum class Style { small = 0, large = 1, regular = small, selection = large };
  /** Native integer values; enumerator names describe their observed behavior. */
  enum class LiftedContentMode { preserveSource = 0, hideSource = 1 };
  enum class InteractionSource { contact, viewMotion };
  static std::shared_ptr<UIView> init() { return new_shared<LensView>(); }
  explicit LensView(Style style = Style::regular);
  explicit LensView(NXRect frame, Style style = Style::small);
  /** Counterpart of initWithRestingBackground:. The lens owns the supplied
      view inside its shared resting host; nullptr creates a plain view. */
  explicit LensView(std::shared_ptr<UIView> restingBackground, Style style = Style::small);
  ~LensView() override;

  [[nodiscard]] Style style() const { return _style; }
  void setStyle(Style style);
  [[nodiscard]] bool isLifted() const { return _lifted; }
  void setLifted(bool lifted, bool animated = false);
  using LiftCompletion=std::function<void(bool,bool)>;
  /** Native four-argument lift entry. Animated lowering waits for the captured
      spec's minimum lifted lifetime. Its alongside block runs when lowering
      starts; completions collect until the lift group settles. Same-state calls
      run alongside immediately, without completion or cancelling a pending
      unlift. The two-argument nonanimated setter forces an immediate snap.
      Normal completion reports (true,false); native flag names are unverified. */
  void setLifted(bool lifted, bool animated, const std::function<void()>& alongsideAnimations, LiftCompletion completion);

  /** Color-dependent foreground blending for a semantic selected source.
      Defaults false, preserving caller RGB ink. The containing control may
      enable it for system-colored icons/labels, independently of lift. */
  [[nodiscard]] bool isContentVibrancyEnabled() const { return _contentVibrancy; }
  void setContentVibrancyEnabled(bool enabled);

  /** Optional source magnification about the lens center, interpolated with
      lift progress. Defaults to 1, matching a standalone native lens whose
      caller has not enlarged its source. Must be finite and at least 1.
      Controls may instead scale individual source items about their own
      centers, as UIKit's tab bar does; do not apply both to the same content. */
  [[nodiscard]] NXFloat liftedContentMagnification() const { return _liftedContentMagnification; }
  void setLiftedContentMagnification(NXFloat magnification);

  /** Opt-in elastic contact response. The containing control continues to own
      selection, model frame, and lifted state. Explicit hooks also work when
      this view's ordinary user interaction is disabled. */
  [[nodiscard]] bool isInteractive() const;
  void setInteractive(bool interactive);
  [[nodiscard]] InteractionSource interactionSource() const;
  /** Exclusive force source: contact supports stationary knobs; viewMotion
      samples global presentation geometry while lifted and settling. Resting
      placement and ancestor movement do not activate it. Elasticity stays active
      while lifted, then fades to identity within two seconds of lowering,
      even during motion;
      lift geometry and optical state remain independent. The finite fade and
      contact-driven deformation are NXKit extensions; native calibration uses
      viewMotion. */
  void setInteractionSource(InteractionSource source);
  /** Contact location and velocity are in the current superview's coordinates
      (points and points/second). Keep that coordinate space stable for the
      contact lifetime; removal/reparenting cancels the elastic response. */
  void beginInteraction(NXPoint location);
  /** The one-argument update estimates velocity from a monotonic clock;
      provide velocity explicitly for gesture recognizers and deterministic replay. */
  void updateInteraction(NXPoint location);
  void updateInteraction(NXPoint location, NXPoint velocity);
  /** Ends contact without retiring elasticity while still lifted. Contact-only
      use (without a lifted state) begins the retirement fade here. */
  void endInteraction(NXPoint velocity = {}, bool cancelled = false);
  /** Additional visual-only affine in lens-local coordinates. This is the
      same value used by the root presentation layer, before bounds origin,
      so a containing control can align its content punchout exactly. */
  [[nodiscard]] NXAffineTransform interactionTransform() const;

  [[nodiscard]] std::shared_ptr<UIView> contentView() const { return _content; }
  /** Optional full selected-content source. Stored weakly; nullptr uses
      contentView(). The source must share a view ancestor with the lens and
      must not contain it. Its complete presented bounds are sampled before
      the finished lens is clipped. Source ancestor visibility and opacity
      remain effective; their output masks do not preclip the optical input.
      hideSource mode suppresses its ordinary output so translucent and
      antialiased ink is composited once. Default preserveSource keeps it visible. */
  void setLiftedContentView(const std::shared_ptr<UIView> &source);
  [[nodiscard]] LiftedContentMode liftedContentMode() const { return _liftedContentMode; }
  void setLiftedContentMode(LiftedContentMode mode);
  [[nodiscard]] std::shared_ptr<UIView> liftedContentView() const {
    return _liftedContent.lock();
  }
  /** Clear by default. The caller supplies the resting fill/content. Its
      opacity is preserved while an internal host fades it during lifting. */
  [[nodiscard]] std::shared_ptr<UIView> restingBackgroundView() const {
    return _resting;
  }
  [[nodiscard]] bool hasCustomRestingBackground() const { return _hasCustomRestingBackground; }
  [[nodiscard]] std::optional<UIColor> restingBackgroundColor() const;
  void setRestingBackgroundColor(std::optional<UIColor> color);
  [[nodiscard]] std::optional<UIColor> restingBorderColor() const { return _restingBorderColor; }
  void setRestingBorderColor(std::optional<UIColor> color);
  /** Mirrors the native resting-shadow configuration. The shadow belongs to
      the unclipped resting host and fades with its fill, beneath the optics. */
  [[nodiscard]] std::shared_ptr<UIShadowProperties> restingShadowProperties() const { return _restingShadow; }
  void setRestingShadowProperties(std::shared_ptr<UIShadowProperties> properties);
  /** Portable counterpart of the native lens's private backdrop policy.
      Controls may disable sustained warping independently of transition blur. */
  [[nodiscard]] bool warpsContentBelow() const { return _warpsContentBelow; }
  void setWarpsContentBelow(bool value);

  void setFrame(NXRect frame) override;
  void setBounds(NXRect bounds) override;
  void layoutSubviews() override;
  void traitCollectionDidChange(
      std::shared_ptr<UITraitCollection> previous) override;
  bool applyXMLAttribute(const std::string &name,
                         const std::string &value) override;

private:
  friend class UISlider;
  friend class UISegmentedControl;
  friend class UITabBarView;
  friend class LensViewTestHarness;
  // A containing control can synchronize optics and its resting fill with
  // its geometry clock without starting the lens's independent lift spring.
  void setControlLift(bool lifted, NXFloat progress, NXFloat restingOpacity, NXFloat opticalProgress, NXSize materialReferenceSize);
  struct Animation;
  void updateLayout();
  void updateMaterial();
  void updateDisplayScale();
  void advance(double seconds);
  void advanceState(double seconds);
  void updateLiftPresentation(NXFloat previousProgress, bool positionChanged = false);
  void holdLift();
  void animateSelectionTravel(NXPoint from);
  void beginTrackingTravel(NXFloat from, NXFloat target);
  bool retargetTrackingTravel(NXFloat target);
  std::optional<NXFloat> trackingTravelPosition() const;
  void stopTrackingTravel();
  bool selectionTravelHasSettled();
  void landAfterSelectionTravel();
  void applyLifted(bool lifted, bool animated);
  void performLiftTransition(bool lifted, bool animated, const std::function<void()>& alongsideAnimations, LiftCompletion completion);
  void wakeAnimation();
  bool viewMotionIsActive() const;
  void restartElasticResponse();
  void retireElasticResponse();
  void prepareViewMotion();
  std::optional<std::pair<NXPoint,NXAffineTransform>> motionPose();
  void resetInteraction();
  void applyInteractionTransform(NXAffineTransform transform);
  void observeTouch(UITouchPhase phase, const std::shared_ptr<UITouch>& touch);
  void setSourceOwnership(const std::shared_ptr<CALayer> &source, bool owned);
  Style _style;
  bool _lifted = false;
  bool _contentVibrancy = false;
  bool _warpsContentBelow = false;
  LiftedContentMode _liftedContentMode=LiftedContentMode::preserveSource;
  NXFloat _progress = 0;
  std::function<void(NXFloat)> _liftProgressChanged;
  NXFloat _liftedContentMagnification = 1;
  NXFloat _resolvedDisplayScale = 0;
  NXSize _materialSize;
  std::shared_ptr<UIView> _restingHost;
  std::shared_ptr<UIView> _resting;
  std::shared_ptr<UIShadowProperties> _restingShadow;
  std::optional<UIColor> _restingBorderColor;
  std::optional<UIColor> _restingBackgroundColor;
  bool _hasCustomRestingBackground=false;
  std::shared_ptr<UIView> _content;
  std::shared_ptr<BackdropEffectView> _warpBackdrop;
  std::shared_ptr<BackdropEffectView> _optics;
  std::shared_ptr<UIView> _contact;
  std::weak_ptr<UIView> _liftedContent;
  std::weak_ptr<CALayer> _registeredSource;
  std::unique_ptr<Animation> _animation;
};
} // namespace NXKit
