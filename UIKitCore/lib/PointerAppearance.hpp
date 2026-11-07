#pragma once

namespace NXKit::Internal {
// Main-thread backend bridge used by component pointer interactions. The
// platform cursor is restored when the interaction leaves or is disabled.
void setPointerHidden(const void* owner, bool hidden);
}
