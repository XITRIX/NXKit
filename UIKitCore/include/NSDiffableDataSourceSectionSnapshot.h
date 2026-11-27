#pragma once
#include <algorithm>
#include <optional>
#include <stdexcept>
#include <vector>
namespace NXKit {
/** Hierarchical section snapshot subset: append, expand/collapse and visible
    ordering. Reparenting, deletion and animated tree diffs remain pending. */
template <class Item> class NSDiffableDataSourceSectionSnapshot {
  struct Node {
    Item item;
    std::optional<Item> parent;
  };
  std::vector<Node> _nodes;
  std::vector<Item> _expanded;

public:
  void append(const std::vector<Item> &items, std::optional<Item> parent = {}) {
    if (parent && !contains(*parent))
      throw std::invalid_argument("Unknown snapshot parent");
    for (const auto &item : items) {
      if (contains(item))
        throw std::invalid_argument("Duplicate snapshot item");
      _nodes.push_back({item, parent});
    }
  }
  bool contains(const Item &item) const {
    return std::any_of(_nodes.begin(), _nodes.end(),
                       [&](const auto &n) { return n.item == item; });
  }
  bool hasChildren(const Item &item) const {
    return std::any_of(_nodes.begin(), _nodes.end(), [&](const auto &n) {
      return n.parent && *n.parent == item;
    });
  }
  bool isExpanded(const Item &item) const {
    return std::find(_expanded.begin(), _expanded.end(), item) !=
           _expanded.end();
  }
  void expand(const std::vector<Item> &items) {
    for (const auto &item : items) {
      if (!contains(item))
        throw std::invalid_argument("Unknown expanded item");
      if (!isExpanded(item))
        _expanded.push_back(item);
    }
  }
  void collapse(const std::vector<Item> &items) {
    for (const auto &item : items)
      std::erase(_expanded, item);
  }
  std::vector<Item> items() const {
    std::vector<Item> result;
    for (const auto &node : _nodes)
      result.push_back(node.item);
    return result;
  }
  std::vector<Item> visibleItems() const {
    std::vector<Item> result;
    const auto visit = [&](auto &&visit, std::optional<Item> parent) -> void {
      for (const auto &node : _nodes)
        if (node.parent == parent) {
          result.push_back(node.item);
          if (isExpanded(node.item))
            visit(visit, node.item);
        }
    };
    visit(visit, {});
    return result;
  }
};
} // namespace NXKit
