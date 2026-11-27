#pragma once
#include <UISearchBar.h>
#include <UISearchControllerInterface.h>
#include <UIViewController.h>
namespace NXKit {
class UISearchController;
class UISearchControllerDelegate {
public:
  virtual ~UISearchControllerDelegate() = default;
  virtual void
  willPresentSearchController(const std::shared_ptr<UISearchController> &) {}
  virtual void
  didPresentSearchController(const std::shared_ptr<UISearchController> &) {}
  virtual void
  willDismissSearchController(const std::shared_ptr<UISearchController> &) {}
  virtual void
  didDismissSearchController(const std::shared_ptr<UISearchController> &) {}
};
class UISearchResultsUpdating {
public:
  virtual ~UISearchResultsUpdating() = default;
  virtual void updateSearchResultsForSearchController(
      const std::shared_ptr<UISearchController> &) = 0;
};
/** Initial inline-results search controller. Separate results-controller
    presentation, dimming and full search activation animation are pending. */
class UISearchController : public UIViewController,
                           public UISearchControllerInterface {
public:
  UISearchController();
  std::weak_ptr<UISearchControllerDelegate> delegate;
  std::weak_ptr<UISearchResultsUpdating> searchResultsUpdater;
  std::shared_ptr<UISearchBar> searchBar() const { return _searchBar; }
  std::shared_ptr<UIView> searchBarView() const override { return _searchBar; }
  bool isActive() const { return _active; }
  void setActive(bool active);
  void loadView() override { setView(_searchBar); }

private:
  class SearchDelegate;
  std::shared_ptr<SearchDelegate> _searchDelegate;
  std::shared_ptr<UISearchBar> _searchBar;
  bool _active = false;
};
} // namespace NXKit
