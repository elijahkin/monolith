#include "minimax.hpp"

#include <cstddef>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "gtest/gtest.h"

namespace {

struct ToyMove {
  static constexpr int kMaxMoves = 4;
  int id;
};

class ToyTree {
 public:
  ToyTree& SetChildren(std::vector<int> path, std::vector<int> child_ids) {
    children_[std::move(path)] = std::move(child_ids);
    return *this;
  }

  ToyTree& SetValue(std::vector<int> path, Score value) {
    values_[std::move(path)] = value;
    return *this;
  }

  [[nodiscard]] const std::vector<int>& ChildrenFor(
      const std::vector<int>& path) const {
    static const std::vector<int> kEmpty;
    const auto it = children_.find(path);
    return it == children_.end() ? kEmpty : it->second;
  }

  Score ValueFor(const std::vector<int>& path) const {
    const auto it = values_.find(path);
    EXPECT_NE(it, values_.end());
    return it->second;
  }

 private:
  std::map<std::vector<int>, std::vector<int>> children_;
  std::map<std::vector<int>, Score> values_;
};

class ToyState final {
 public:
  using MoveT = ToyMove;
  struct MoveUndo {};

  explicit ToyState(const ToyTree& tree) : tree_(tree) {}

  void MakeMove(const ToyMove& move, MoveUndo /*undo*/) {
    path_.push_back(move.id);
  }

  void UnmakeMove(const ToyMove& /*move*/, MoveUndo /*undo*/) {
    path_.pop_back();
  }

  [[nodiscard]] size_t FillLegalMoves(ToyMove* buffer, size_t capacity) const {
    const auto& ids = tree_.ChildrenFor(path_);
    size_t n = 0;
    for (int id : ids) {
      if (n == capacity) {
        break;
      }
      buffer[n++] = ToyMove{.id = id};
    }
    return n;
  }

  [[nodiscard]] bool IsOver() const { return false; }
  [[nodiscard]] std::string ToString() const { return "toy"; }
  [[nodiscard]] std::optional<ToyMove> Parse(
      const std::string& /*input*/) const {
    return std::nullopt;
  }

  [[nodiscard]] const std::vector<int>& Path() const { return path_; }

 private:
  const ToyTree& tree_;
  std::vector<int> path_;
};

struct SearchResult {
  Score value;
  int move_id;
  size_t nodes;
  size_t leaves;
};

SearchResult RunSearch(ToyState& state, int max_plies, const ToyTree& tree) {
  auto evaluate = [&tree](const ToyState& state) {
    return tree.ValueFor(state.Path());
  };
  MinimaxSearch<ToyState, decltype(evaluate)> search(state, max_plies,
                                                     evaluate);
  const ToyMove move = search.Search();
  return SearchResult{
      .value = search.BestValue(),
      .move_id = move.id,
      .nodes = search.NodesVisitedCount(),
      .leaves = search.LeafNodesCount(),
  };
}

TEST(MinimaxSearch, OnePlyPicksLargestLeaf) {
  ToyTree tree;
  tree.SetChildren({}, {0, 1}).SetValue({0}, 3.0).SetValue({1}, 7.0);

  ToyState state(tree);
  const SearchResult result = RunSearch(state, 1, tree);

  EXPECT_DOUBLE_EQ(result.value, 7.0);
  EXPECT_EQ(result.move_id, 1);
  EXPECT_EQ(result.nodes, 3UL);
  EXPECT_EQ(result.leaves, 2UL);
}

TEST(MinimaxSearch, TwoPlyOpponentMinimizes) {
  ToyTree tree;
  tree.SetChildren({}, {0, 1});
  tree.SetChildren({0}, {0, 1}).SetChildren({1}, {0, 1});
  tree.SetValue({0, 0}, 3.0).SetValue({0, 1}, 5.0);
  tree.SetValue({1, 0}, 2.0).SetValue({1, 1}, 9.0);

  ToyState state(tree);
  const SearchResult result = RunSearch(state, 2, tree);

  EXPECT_DOUBLE_EQ(result.value, 3.0);
  EXPECT_EQ(result.move_id, 0);
  EXPECT_EQ(result.nodes, 7UL);
}

TEST(MinimaxSearch, ThreePlyAlternatesMaxMinMax) {
  ToyTree tree;
  tree.SetChildren({}, {0, 1});
  tree.SetChildren({0}, {0, 1}).SetChildren({1}, {0, 1});
  tree.SetChildren({0, 0}, {0, 1}).SetChildren({0, 1}, {0, 1});
  tree.SetChildren({1, 0}, {0, 1}).SetChildren({1, 1}, {0, 1});
  tree.SetValue({0, 0, 0}, 1.0).SetValue({0, 0, 1}, 8.0);
  tree.SetValue({0, 1, 0}, 2.0).SetValue({0, 1, 1}, 9.0);
  tree.SetValue({1, 0, 0}, 3.0).SetValue({1, 0, 1}, 10.0);
  tree.SetValue({1, 1, 0}, 4.0).SetValue({1, 1, 1}, 5.0);

  ToyState state(tree);
  const SearchResult result = RunSearch(state, 3, tree);

  EXPECT_DOUBLE_EQ(result.value, 8.0);
  EXPECT_EQ(result.move_id, 0);
}

TEST(MinimaxSearch, TiesPickFirstMove) {
  ToyTree tree;
  tree.SetChildren({}, {0, 1}).SetValue({0}, 5.0).SetValue({1}, 5.0);

  ToyState state(tree);
  const SearchResult result = RunSearch(state, 1, tree);

  EXPECT_DOUBLE_EQ(result.value, 5.0);
  EXPECT_EQ(result.move_id, 0);
}

}  // namespace
