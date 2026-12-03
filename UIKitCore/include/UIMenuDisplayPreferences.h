#pragma once

#include <optional>

namespace NXKit {

class UIMenuDisplayPreferences {
public:
    // An empty value leaves the line limit up to the menu presenter.
    [[nodiscard]] std::optional<int> maximumNumberOfTitleLines() const { return _maximumNumberOfTitleLines; }
    void setMaximumNumberOfTitleLines(std::optional<int> lines);

private:
    std::optional<int> _maximumNumberOfTitleLines;
};

}
