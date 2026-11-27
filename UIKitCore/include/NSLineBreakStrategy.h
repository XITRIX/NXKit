#pragma once
#include <cstdint>
namespace NXKit {
// Initial portable label strategy subset. Standard/pushOut optimize short,
// nontruncated multiline labels; full linguistic strategies remain pending.
enum class NSLineBreakStrategy : std::uint32_t {
  none = 0,
  pushOut = 1,
  standard = 0xffff
};
} // namespace NXKit
