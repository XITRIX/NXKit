#pragma once

// Analytic oscillator originally adapted from liquid_glass_widgets' glass_spring.dart.
// Size policy, centered stretch and pull curves calibrated from UIKit traces;
// see docs/liquid-glass-interaction for runtime evidence and remaining limits.
// Copyright 2025 Tim Lehmann for whynotmake.it
// Copyright (c) 2024–2026 Sebastian Degenaar
// SPDX-License-Identifier: MIT. See licenses/liquid_glass_widgets-MIT.txt.

#include <Geometry.h>
#include <NXAffineTransform.h>

#include <algorithm>
#include <cmath>
#include <numbers>

namespace NXKit::Internal {

struct GlassSpring {
    double value = 0;
    double velocity = 0;

    // Exact damped oscillator, preserving velocity on retarget. Independent of
    // refresh rate and stable after a stalled frame (unlike Euler integration).
    void advance(double target, double dt, double duration, double bounce) {
        const double omega = 2 * std::numbers::pi / duration;
        const double zeta = 1 - bounce;
        const double displacement = value - target;
        const double decay = std::exp(-zeta * omega * dt);
        if (bounce == 0) {
            const double coefficient = velocity + omega * displacement;
            value = target + (displacement + coefficient * dt) * decay;
            velocity = (velocity - omega * coefficient * dt) * decay;
        } else {
            const double frequency = omega * std::sqrt(1 - zeta * zeta);
            const double coefficient = (velocity + zeta * omega * displacement) / frequency;
            const double cosine = std::cos(frequency * dt);
            const double sine = std::sin(frequency * dt);
            const double wave = displacement * cosine + coefficient * sine;
            value = target + decay * wave;
            velocity = decay * (-zeta * omega * wave
                + frequency * (coefficient * cosine - displacement * sine));
        }
        if (std::abs(value - target) < 0.0001 && std::abs(velocity) < 0.001) {
            value = target;
            velocity = 0;
        }
    }

    bool atRest(double target) const { return value == target && velocity == 0; }
};

struct GlassInteraction {
    enum class Profile { control, menu, sheet };

    bool pressed = false;
    GlassSpring inflation;
    GlassSpring dragX;
    GlassSpring dragY;
    GlassSpring stretchX;
    GlassSpring stretchY;
    GlassSpring sheetMotionX;
    GlassSpring sheetMotionY;
    NXPoint dragTarget;
    NXPoint displacement;
    NXPoint location;
    NXPoint contactOrigin;
    NXPoint sheetMovement;
    NXSize interactionSize = {52, 52};
    double glowProgress = 0;
    GlassSpring lightSpread;
    Profile profile = Profile::control;
    NXFloat menuHorizontalAnchor = .5f;

    bool menuPanel() const { return profile == Profile::menu; }
    bool sheet() const { return profile == Profile::sheet; }

    void begin(NXPoint point) {
        contactOrigin = point;
        sheetMovement = {};
        sheetMotionX = {};
        sheetMotionY = {};
        move(point, {});
    }

    void move(NXPoint point, NXPoint delta) {
        if (!std::isfinite(point.x) || !std::isfinite(point.y)
            || !std::isfinite(delta.x) || !std::isfinite(delta.y)) return;
        location = point;
        displacement = delta;
        if (!sheet()) updateDragTarget();
    }

    static bool validSize(NXSize size) {
        return std::isfinite(size.width) && std::isfinite(size.height)
            && size.width > 0 && size.height > 0;
    }

    // Measured on UIKit 27.0 using public XCTest gestures and live presentation
    // layers. These are fitted behavior, not a documented Apple size contract.
    static double sizeWeight(double dimension) {
        return std::clamp((dimension - 44) / 116, 0.0, 1.0);
    }

    static bool usesLargeResponse(NXSize size) {
        return std::max(size.width, size.height) >= 120;
    }

    double spreadTarget() const {
        return pressed ? std::clamp((static_cast<double>(displacement.magnitude()) - 4) / 42, 0.0, 1.0) : 0;
    }

    double inflationTarget() const { return pressed && !menuPanel() ? 1 : 0; }

    void updateDragTarget() {
        if (!validSize(interactionSize)) { dragTarget = {}; return; }
        if (menuPanel()) {
            // Inside the pane, motion is nearly stationary. Beyond either
            // edge, the direction of the pull follows how far the finger has
            // travelled past the resting outline.
            const auto pull = [](double delta, double contact, double length) {
                return .01 * delta + (contact - std::clamp(contact, 0.0, length)) / 12;
            };
            dragTarget = {static_cast<NXFloat>(pull(displacement.x, location.x, interactionSize.width)),
                          static_cast<NXFloat>(pull(displacement.y, location.y, interactionSize.height))};
            return;
        }
        const double resistance = usesLargeResponse(interactionSize)
            ? 3 + 9 * sizeWeight(std::min(interactionSize.width, interactionSize.height)) : 1;
        const auto pull = [resistance](double delta, double dimension) {
            // Resistance changes at the edge, independently on each axis.
            // This also keeps diagonal input from reducing either axis's pull.
            const double distance = std::abs(delta);
            return std::copysign((distance + 3 * std::max(0.0, distance - dimension * .5))
                * dimension / (8000 * resistance), delta);
        };
        dragTarget = NXPoint(pull(displacement.x, interactionSize.width),
                             pull(displacement.y, interactionSize.height));
    }

    void advance(double dt, NXSize size) {
        if (!std::isfinite(dt) || dt <= 0) return;
        interactionSize = size;
        if (sheet()) advanceSheet(dt, size);
        else advanceControlOrMenu(dt, size);
        glowProgress = std::clamp(glowProgress + (pressed ? dt / 0.150 : -dt / 0.060), 0.0, 1.0);
        lightSpread.advance(spreadTarget(), dt, .20, 0);
    }

    void advanceControlOrMenu(double dt, NXSize size) {
        updateDragTarget();
        const double weight = validSize(size) && usesLargeResponse(size)
            ? sizeWeight(std::max(size.width, size.height)) : 0;
        const double pressDuration = std::lerp(2 * std::numbers::pi / 24, 2 * std::numbers::pi / 20, weight);
        const double releaseDuration = std::lerp(.4, .358, weight);
        const double releaseBounce = std::lerp(.625, .4, weight);
        inflation.advance(inflationTarget(), dt, pressed ? pressDuration : releaseDuration,
                          pressed ? .375 : releaseBounce);
        const double dragDuration = pressed
            ? std::lerp(2 * std::numbers::pi / 22, 2 * std::numbers::pi / 18, weight) : releaseDuration;
        dragX.advance(pressed ? dragTarget.x : 0, dt, dragDuration, pressed ? .375 : releaseBounce);
        dragY.advance(pressed ? dragTarget.y : 0, dt, dragDuration, pressed ? .375 : releaseBounce);
        // Deformation follows unsigned pull, independently of translation.
        // Reversing the finger must not flip the current shape instantly; both
        // presentation values and their velocities survive the new target.
        stretchX.advance(pressed ? std::abs(dragTarget.x) : 0, dt, dragDuration, pressed ? .375 : releaseBounce);
        stretchY.advance(pressed ? std::abs(dragTarget.y) : 0, dt, dragDuration, pressed ? .375 : releaseBounce);
    }

    void advanceSheet(double dt, NXSize size) {
        const bool large = validSize(size) && usesLargeResponse(size);
        const double weight = large ? sizeWeight(std::min(size.width, size.height)) : 0;
        const double response = std::lerp(.40, .36, weight);
        const double bounce = 1 - std::lerp(.375, .60, weight);
        inflation.advance(inflationTarget(), dt, response, bounce);

        if (pressed && validSize(size)) {
            // The sheet flex path counts in-bounds travel at one-quarter
            // strength. Travel beyond the resting outline counts in full.
            const double scaleDistance = large ? std::lerp(6000.0, 24000.0, weight) : 2000.0;
            const auto flex = [scaleDistance](double delta, double start, double length) {
                start = std::clamp(start, 0.0, length);
                const double inside = std::abs(std::clamp(start + delta, 0.0, length) - start);
                return (std::abs(delta) - .75 * inside) / scaleDistance;
            };
            const double pullX = flex(displacement.x, contactOrigin.x, size.width);
            const double pullY = flex(displacement.y, contactOrigin.y, size.height);

            // Track acceleration of the panel itself. An in-place finger drag
            // stretches the glass without adding motion from a detent change.
            constexpr double movementNormalization = 10000;
            constexpr double movementScalePoints = 10;
            const double omega = 2 * std::numbers::pi / response;
            const auto movement = [&](GlassSpring& travel, double delta) {
                travel.advance(delta, dt, response, 0);
                const double acceleration = 2 * omega * travel.velocity - omega * omega * (delta - travel.value);
                return std::clamp(acceleration / movementNormalization, -1.0, 1.0);
            };
            const double movementX = movement(sheetMotionX, sheetMovement.x);
            const double movementY = movement(sheetMotionY, sheetMovement.y);
            const double scaleX = std::min(movementScalePoints / size.width, .10);
            const double scaleY = std::min(movementScalePoints / size.height, .10);
            stretchX = {pullX - pullY + scaleX * (movementX - movementY)};
            stretchY = {pullY - pullX + scaleY * (movementY - movementX)};
            const auto drift = [](double pull, double length, double delta, double movement, double velocity) {
                return std::copysign(pull * length, delta) - .5 * length * movement * std::copysign(1, velocity);
            };
            dragTarget = {static_cast<NXFloat>(drift(pullX, size.width, displacement.x, scaleX * movementX, sheetMotionX.velocity)),
                          static_cast<NXFloat>(drift(pullY, size.height, displacement.y, scaleY * movementY, sheetMotionY.velocity))};
        } else {
            dragTarget = {};
            stretchX.advance(0, dt, response, bounce);
            stretchY.advance(0, dt, response, bounce);
        }
        dragX.advance(dragTarget.x, dt, response, bounce);
        dragY.advance(dragTarget.y, dt, response, bounce);
    }

    void advance(double dt) { advance(dt, interactionSize); }

    NXFloat glow() const {
        // Flutter Curves.easeOut: cubic Bezier (0, 0, 0.58, 1).
        // Invert x(t), then evaluate y(t), instead of approximating the curve
        // with a frame-rate-dependent easing step.
        if (glowProgress == 0 || glowProgress == 1) return glowProgress;
        double low = 0, high = 1;
        for (int i = 0; i < 16; ++i) {
            const double t = (low + high) * 0.5;
            const double x = 3 * (1 - t) * t * t * 0.58 + t * t * t;
            if (x < glowProgress) low = t;
            else high = t;
        }
        const double t = (low + high) * 0.5;
        return t * t * (3 - 2 * t);
    }

    bool atRest() const {
        const bool stretchAtRest = (pressed && sheet()) ||
            (stretchX.atRest(pressed ? std::abs(dragTarget.x) : 0)
             && stretchY.atRest(pressed ? std::abs(dragTarget.y) : 0));
        const bool movementAtRest = !pressed || !sheet() || !validSize(interactionSize) ||
            (sheetMotionX.atRest(sheetMovement.x) && sheetMotionY.atRest(sheetMovement.y));
        return inflation.atRest(inflationTarget())
            && dragX.atRest(pressed ? dragTarget.x : 0)
            && dragY.atRest(pressed ? dragTarget.y : 0)
            && stretchAtRest && movementAtRest
            && lightSpread.atRest(spreadTarget())
            && glowProgress == (pressed ? 1 : 0);
    }

    NXAffineTransform transform(NXSize size) const {
        if (!validSize(size)) return NXAffineTransform::identity;
        const double dimension = std::max(size.width, size.height);
        const double growth = usesLargeResponse(size)
            ? std::lerp(16.0, 4.0, sizeWeight(std::min(size.width, size.height))) : 16;
        const double pressScale = 1 + growth / std::max(16.0, dimension) * inflation.value;
        if (sheet()) {
            const double sx = std::clamp(pressScale + stretchX.value, .90, 1.10);
            const double sy = std::clamp(pressScale + stretchY.value, .90, 1.10);
            return NXAffineTransform(sx, 0, 0, sy, size.width * .5 * (1 - sx) + dragX.value,
                size.height * .5 * (1 - sy) + dragY.value);
        }
        // Equal and opposite stretch preserves the mean inflation. A menu
        // can pin its trailing edge and applies its pull in screen points.
        const double pullStretch = stretchX.value / size.width - stretchY.value / size.height;
        const double stretch = std::clamp(pullStretch * (menuPanel() ? 2.0 / 3.0 : 1), -.45, .45);
        const double sx = pressScale + stretch;
        const double sy = pressScale - stretch;
        const auto anchorX = menuPanel() ? menuHorizontalAnchor : .5;
        return NXAffineTransform(
            sx, 0, 0, sy,
            size.width * anchorX * (1 - sx) + (menuPanel() ? 1 : sx) * dragX.value,
            size.height * .5 * (1 - sy) + (menuPanel() ? 1 : sy) * dragY.value
        );
    }
};

}
