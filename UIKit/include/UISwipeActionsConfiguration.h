#pragma once
#include <UIContextualAction.h>
#include <vector>
namespace NXKit {
class UISwipeActionsConfiguration {
public:
  static std::shared_ptr<UISwipeActionsConfiguration> configurationWithActions(
      std::vector<std::shared_ptr<UIContextualAction>> actions) {
    return std::make_shared<UISwipeActionsConfiguration>(std::move(actions));
  }
  explicit UISwipeActionsConfiguration(
      std::vector<std::shared_ptr<UIContextualAction>> actions = {})
      : _actions(std::move(actions)) {
    for (auto action : _actions)
      if (!action)
        throw std::invalid_argument("Null swipe action");
  }
  const auto &actions() const { return _actions; }
  bool performsFirstActionWithFullSwipe() const { return _fullSwipe; }
  void setPerformsFirstActionWithFullSwipe(bool value) { _fullSwipe = value; }

private:
  std::vector<std::shared_ptr<UIContextualAction>> _actions;
  bool _fullSwipe = true;
};
} // namespace NXKit
