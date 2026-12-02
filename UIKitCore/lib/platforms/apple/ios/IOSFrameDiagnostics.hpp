#pragma once
#include <CoreFoundation/CoreFoundation.h>
#include <cstdint>

namespace NXKit::Internal {
// Retains the real queue when disabled; an instrumented forwarding queue when
// NXKIT_FRAME_METRICS=1. No waits, validation, capture, or rendering changes.
CFTypeRef makeIOSDiagnosticQueue(CFTypeRef queue);
void observeIOSDrawable(CFTypeRef drawable);
void observeIOSPipelineFailures(std::uint64_t failures);
bool iosRotationDiagnosticsEnabled();
void observeIOSRotationStart(double start, double duration, double sourceWidth, double sourceHeight,
                             double destinationWidth, double destinationHeight);
void observeIOSRotationTick(double callbackTime, double targetTime, const char* outcome, std::uint64_t frame);
void observeIOSRotationDrawable(double acquisitionMs, const char* outcome,
                                int wantedWidth, int wantedHeight, int width, int height,
                                double viewportWidth, double viewportHeight, double sampleTime);
}
