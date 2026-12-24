#pragma once
#include <Geometry.h>
#include <UIKeyInput.h>
#include <compare>
#include <cstddef>
#include <memory>
#include <optional>
#include <vector>

namespace NXKit {
class UIView;
class UIMenu;
class UITextInput;
namespace Internal { struct TextGeometry; class TextGesture; struct TextSession; }

// NXKit presentation policy. inline_ avoids the C++ keyword.
enum class UITextInputPresentation { automatic, inline_, overlay };
enum class UIKeyboardType {
  default_, asciiCapable, numbersAndPunctuation, url, numberPad, phonePad,
  namePhonePad, emailAddress, decimalPad, twitter, webSearch, asciiCapableNumberPad,
  alphabet = asciiCapable
};
enum class UIKeyboardAppearance { default_, dark, light, alert = dark };
enum class UIReturnKeyType { default_, go, google, join, next, route, search, send, yahoo, done, emergencyCall, continue_ };
enum class UITextAutocapitalizationType { none, words, sentences, allCharacters };
enum class UITextAutocorrectionType { default_, no, yes };
enum class UITextSpellCheckingType { default_, no, yes };
enum class UITextSmartQuotesType { default_, no, yes };
enum class UITextSmartDashesType { default_, no, yes };
enum class UITextSmartInsertDeleteType { default_, no, yes };
enum class UITextInlinePredictionType { default_, no, yes };
enum class UITextMathExpressionCompletionType { default_, no, yes };
enum class UIWritingToolsBehavior { none = -1, default_, complete, limited };
enum class UIWritingToolsResultOptions : unsigned { default_ = 0, plainText = 1, richText = 2, list = 4, table = 8 };
constexpr UIWritingToolsResultOptions operator|(UIWritingToolsResultOptions a, UIWritingToolsResultOptions b) {
  return UIWritingToolsResultOptions(unsigned(a) | unsigned(b));
}
enum class UITextContentType {
  username, password, newPassword, oneTimeCode, emailAddress, telephoneNumber,
  name, givenName, familyName, nickname, organizationName, jobTitle, url,
  fullStreetAddress, streetAddressLine1, streetAddressLine2, addressCity,
  addressState, postalCode, countryName, creditCardNumber,
  namePrefix, middleName, nameSuffix, location, addressCityAndState, sublocality,
  shipmentTrackingNumber, flightNumber, dateTime, birthdate, birthdateDay,
  birthdateMonth, birthdateYear, creditCardSecurityCode, creditCardName,
  creditCardGivenName, creditCardMiddleName, creditCardFamilyName, creditCardExpiration,
  creditCardExpirationMonth, creditCardExpirationYear, creditCardType, cellularEID,
  cellularIMEI, cellularIMEI1, cellularIMEI2, cellularNAL
};
enum class UITextStorageDirection { forward, backward };
enum class UITextLayoutDirection { right = 2, left, up, down };
enum class UITextGranularity { character, word, sentence, paragraph, line, document };
enum class NSWritingDirection { natural = -1, leftToRight, rightToLeft };

// Like NSString and SkParagraph, offsets count UTF-16 code units. The public
// string boundary stays UTF-8. Editing endpoints are grapheme boundaries.
struct UITextPosition {
  size_t offset = 0;
  auto operator<=>(const UITextPosition&) const = default;
};
struct UITextRange {
  UITextPosition start, end;
  bool isEmpty() const { return start == end; }
  size_t length() const { return end >= start ? end.offset - start.offset : 0; }
  bool operator==(const UITextRange&) const = default;
};
struct UITextSelectionRect {
  NXRect rect;
  NSWritingDirection writingDirection = NSWritingDirection::natural;
  bool containsStart = false, containsEnd = false, isVertical = false;
};
class UITextInputDelegate {
public:
  virtual ~UITextInputDelegate() = default;
  virtual void selectionWillChange(UITextInput&) {}
  virtual void selectionDidChange(UITextInput&) {}
  virtual void textWillChange(UITextInput&) {}
  virtual void textDidChange(UITextInput&) {}
};
class UITextInputTokenizer {
public:
  virtual ~UITextInputTokenizer() = default;
  virtual std::optional<UITextRange> rangeEnclosingPosition(UITextPosition, UITextGranularity, UITextStorageDirection) const = 0;
  virtual bool isPositionAtBoundary(UITextPosition, UITextGranularity, UITextStorageDirection) const = 0;
  virtual bool isPositionWithinTextUnit(UITextPosition, UITextGranularity, UITextStorageDirection) const = 0;
  virtual std::optional<UITextPosition> positionToBoundary(UITextPosition, UITextGranularity, UITextStorageDirection) const = 0;
};

class UITextInputTraits {
public:
  virtual ~UITextInputTraits() = default;
#define NX_INPUT_TRAIT(Type, name, Name, initial) \
private: Type _##name = initial; \
public: Type name() const { return _##name; } \
  void set##Name(Type value) { if (_##name != value) { _##name = value; inputTraitsChanged(); } }
  NX_INPUT_TRAIT(UIKeyboardType, keyboardType, KeyboardType, UIKeyboardType::default_)
  NX_INPUT_TRAIT(UIKeyboardAppearance, keyboardAppearance, KeyboardAppearance, UIKeyboardAppearance::default_)
  NX_INPUT_TRAIT(UIReturnKeyType, returnKeyType, ReturnKeyType, UIReturnKeyType::default_)
  NX_INPUT_TRAIT(UITextAutocapitalizationType, autocapitalizationType, AutocapitalizationType, UITextAutocapitalizationType::sentences)
  NX_INPUT_TRAIT(UITextAutocorrectionType, autocorrectionType, AutocorrectionType, UITextAutocorrectionType::default_)
  NX_INPUT_TRAIT(UITextSpellCheckingType, spellCheckingType, SpellCheckingType, UITextSpellCheckingType::default_)
  NX_INPUT_TRAIT(UITextSmartQuotesType, smartQuotesType, SmartQuotesType, UITextSmartQuotesType::default_)
  NX_INPUT_TRAIT(UITextSmartDashesType, smartDashesType, SmartDashesType, UITextSmartDashesType::default_)
  NX_INPUT_TRAIT(UITextSmartInsertDeleteType, smartInsertDeleteType, SmartInsertDeleteType, UITextSmartInsertDeleteType::default_)
  NX_INPUT_TRAIT(UITextInlinePredictionType, inlinePredictionType, InlinePredictionType, UITextInlinePredictionType::default_)
  NX_INPUT_TRAIT(UITextMathExpressionCompletionType, mathExpressionCompletionType, MathExpressionCompletionType, UITextMathExpressionCompletionType::default_)
  NX_INPUT_TRAIT(UIWritingToolsBehavior, writingToolsBehavior, WritingToolsBehavior, UIWritingToolsBehavior::default_)
  NX_INPUT_TRAIT(UIWritingToolsResultOptions, allowedWritingToolsResultOptions, AllowedWritingToolsResultOptions, UIWritingToolsResultOptions::default_)
  NX_INPUT_TRAIT(std::optional<UITextContentType>, textContentType, TextContentType, std::nullopt)
  NX_INPUT_TRAIT(bool, enablesReturnKeyAutomatically, EnablesReturnKeyAutomatically, false)
  NX_INPUT_TRAIT(bool, isSecureTextEntry, SecureTextEntry, false)
#undef NX_INPUT_TRAIT
protected:
  virtual void inputTraitsChanged() = 0;
};

class UITextInput : public UIKeyInput, public UITextInputTraits, public UITextInputTokenizer {
public:
  ~UITextInput() override;
  std::weak_ptr<UITextInputDelegate> inputDelegate;
  UITextInputPresentation inputPresentation() const;
  void setInputPresentation(UITextInputPresentation);
  UITextInputPresentation resolvedInputPresentation() const;
  const UITextInputTokenizer& tokenizer() const { return *this; }
  UITextPosition beginningOfDocument() const { return {}; }
  UITextPosition endOfDocument() const;
  UITextRange selectedTextRange() const;
  void setSelectedTextRange(UITextRange);
  std::optional<UITextRange> markedTextRange() const;
  std::string textInRange(UITextRange) const;
  void replaceRange(UITextRange, const std::string&);
  void insertText(const std::string&) override;
  void deleteBackward() override;
  void deleteForward();
  bool hasText() const override;
  void setMarkedText(std::string) override;
  void setMarkedText(std::string, UITextRange selectedInMarkedText);
  void unmarkText();
  void copy();
  void cut();
  void paste();
  void selectAll();
  UITextRange textRangeFromPosition(UITextPosition, UITextPosition) const;
  std::optional<UITextPosition> positionFromPosition(UITextPosition, std::ptrdiff_t offset) const;
  std::optional<UITextPosition> positionFromPosition(UITextPosition, UITextLayoutDirection, int offset) const;
  std::ptrdiff_t offsetFromPosition(UITextPosition, UITextPosition) const;
  int comparePosition(UITextPosition, UITextPosition) const;
  UITextPosition positionWithinRange(UITextRange, UITextLayoutDirection) const;
  std::optional<UITextRange> characterRangeByExtendingPosition(UITextPosition, UITextLayoutDirection) const;
  std::optional<UITextRange> rangeEnclosingPosition(UITextPosition, UITextGranularity, UITextStorageDirection) const override;
  bool isPositionAtBoundary(UITextPosition, UITextGranularity, UITextStorageDirection) const override;
  bool isPositionWithinTextUnit(UITextPosition, UITextGranularity, UITextStorageDirection) const override;
  std::optional<UITextPosition> positionToBoundary(UITextPosition, UITextGranularity, UITextStorageDirection) const override;
  NXRect caretRectForPosition(UITextPosition);
  NXRect firstRectForRange(UITextRange);
  std::vector<UITextSelectionRect> selectionRectsForRange(UITextRange);
  UITextPosition closestPositionToPoint(NXPoint);
  UITextPosition closestPositionToPoint(NXPoint, UITextRange);
  std::optional<UITextRange> characterRangeAtPoint(NXPoint);
  void moveCaret(UITextLayoutDirection, bool extend = false, bool byWord = false);
protected:
  explicit UITextInput(bool multiline);
  void installTextGestures(UIView&);
  bool startInput();
  void stopInput();
  void resetDocument(std::string);
  const std::string& committedText() const;
  std::string displayText() const;
  void layoutInput(UIView&, const std::shared_ptr<UIView>& caret);
  bool editingInline() const;
  UITextPosition selectionPositionToReveal() const;
  bool hitsSelectionHandle(NXPoint point) const;
  virtual bool acceptsEdits() const = 0;
  virtual void inputChanged(bool committed, bool selection) = 0;
  virtual Internal::TextGeometry textGeometry() = 0;
  void inputTraitsChanged() override;
private:
  friend class UIApplication;
  bool usesSDLEvents() const;
  bool startOverlay();
  void applyReplacement(UITextRange, const std::string&, std::optional<UITextRange>);
  friend class Internal::TextGesture;
  friend struct Internal::TextSession;
  struct State;
  std::unique_ptr<State> _input;
  void notifyChange(bool committed, bool selection);
  void showEditMenu();
  void presentEditActions(const std::shared_ptr<UIMenu>&,NXRect);
  void hideEditMenu();
  std::vector<size_t> boundaries(UITextGranularity) const;
  UITextPosition nearest(size_t offset) const;
  size_t displayIndex(UITextPosition) const;
};
}
