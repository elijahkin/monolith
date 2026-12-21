#include <algorithm>
#include <cstddef>
#include <limits>
#include <utility>
#include <vector>

#include "../contracts.hpp"

using Score = double;

struct NoMoveOrdering {
  template <typename State>
  void operator()(const State& /*state*/, typename State::MoveT* /*moves*/,
                  size_t /*count*/, int /*ply*/) const {}
};

template <GameState State, typename Evaluator,
          typename MoveOrderer = NoMoveOrdering>
class MinimaxSearch {
 private:
  using Move = typename State::MoveT;

  State& state_;
  int max_plies_;
  // Root-perspective static evaluation.
  Evaluator leaf_evaluator_;
  MoveOrderer move_orderer_;
  size_t nodes_visited_count_ = 0;
  size_t leaf_nodes_count_ = 0;
  Score best_value_ = 0;

  static constexpr Score kInf = std::numeric_limits<Score>::infinity();
  static constexpr Score kNegInf = -std::numeric_limits<Score>::infinity();

  // https://en.wikipedia.org/wiki/Negamax#Negamax_with_alpha_beta_pruning
  Score Negamax(const Move& move, int ply, Score alpha, Score beta) {
    nodes_visited_count_++;
    typename State::MoveUndo undo;
    state_.MakeMove(move, undo);

    if (ply == max_plies_) {
      const Score side_to_move_sign = (ply % 2 == 0) ? 1.0 : -1.0;
      const Score leaf_value = side_to_move_sign * leaf_evaluator_(state_);
      leaf_nodes_count_++;
      state_.UnmakeMove(move, undo);
      return leaf_value;
    }

    Score value = kNegInf;
    Move buf[Move::kMaxMoves];
    size_t n = state_.FillLegalMoves(buf, Move::kMaxMoves);
    move_orderer_(state_, buf, n, ply);
    for (size_t i = 0; i < n; ++i) {
      value = std::max(value, -Negamax(buf[i], ply + 1, -beta, -alpha));
      if (value >= beta) {
        break;
      }
      alpha = std::max(alpha, value);
    }
    state_.UnmakeMove(move, undo);
    return value;
  }

 public:
  MinimaxSearch(State& state, int max_plies, Evaluator leaf_evaluator,
                MoveOrderer move_orderer = {})
      : state_(state),
        max_plies_(max_plies),
        leaf_evaluator_(std::move(leaf_evaluator)),
        move_orderer_(std::move(move_orderer)) {}

  Move Search() {
    nodes_visited_count_ = 1;
    leaf_nodes_count_ = 0;
    best_value_ = kNegInf;
    std::vector<Move> best_moves;
    Move buf[Move::kMaxMoves];
    size_t n = state_.FillLegalMoves(buf, Move::kMaxMoves);
    move_orderer_(state_, buf, n, 0);
    for (size_t i = 0; i < n; ++i) {
      const Score value = -Negamax(buf[i], 1, kNegInf, kInf);
      if (value > best_value_) {
        best_moves.clear();
        best_moves.push_back(buf[i]);
        best_value_ = value;
      } else if (value == best_value_) {
        best_moves.push_back(buf[i]);
      }
    }
    return best_moves[0];
  }

  Score BestValue() const { return best_value_; }
  [[nodiscard]] size_t NodesVisitedCount() const {
    return nodes_visited_count_;
  }
  [[nodiscard]] size_t LeafNodesCount() const { return leaf_nodes_count_; }
};
