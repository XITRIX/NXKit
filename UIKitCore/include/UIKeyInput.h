#pragma once
#include <string>
namespace NXKit {
/** Keyboard input with portable composition and return routing. */
class UIKeyInput {
public:
  virtual ~UIKeyInput() = default;
  virtual bool hasText() const = 0;
  virtual void insertText(const std::string &) = 0;
  virtual void deleteBackward() = 0;
  virtual void setMarkedText(std::string) = 0;
  virtual void insertReturn() = 0;
};
} // namespace NXKit
