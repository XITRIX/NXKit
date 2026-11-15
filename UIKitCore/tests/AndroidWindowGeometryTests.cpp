#include "platforms/android/AndroidWindowGeometry.hpp"
#include <cmath>
#include <cstdlib>
#include <limits>

using namespace NXKit;
using namespace NXKit::Internal;

static void require(bool value) { if (!value) std::abort(); }
static bool near(float a, float b) { return std::abs(a - b) < 0.001f; }

int main() {
    require(near(androidPointScale(3, 1), 3));
    require(near(androidPointScale(2.75f, 0.5f), 5.5f));
    require(near(androidPointScale(0, 1), 1));
    require(near(androidPointScale(std::numeric_limits<float>::quiet_NaN(), 1), 1));
    require(near(androidPointScale(2, -1), 2));
    // A 1080x2400 physical display at 3x, with top and bottom system bars.
    auto portrait = androidSafeArea({360, 800}, 1080, 2400, 0, 90, 1080, 2250);
    require(near(portrait.top, 30) && near(portrait.bottom, 20));
    require(portrait.left == 0 && portrait.right == 0);
    // Rotation moves the cutout to the left; insets use the current axes.
    auto landscape = androidSafeArea({800, 360}, 2400, 1080, 90, 0, 2250, 1080);
    require(near(landscape.left, 30) && near(landscape.right, 20));
    require(landscape.top == 0 && landscape.bottom == 0);
    // Density changes do not change the physical system-bar geometry.
    auto dense = androidSafeArea({540, 1200}, 1080, 2400, 0, 90, 1080, 2250);
    require(near(dense.top, 45) && near(dense.bottom, 30));
    auto clipped = androidSafeArea({360, 800}, 1080, 2400, -10, -10, 5000, 5000);
    require(clipped == UIEdgeInsets{});
    require(androidSafeArea({}, 0, 0, 0, 0, 0, 0) == UIEdgeInsets{});
}
