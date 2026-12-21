#include <cstddef>
#include <print>
#include <string>

#include "../../../algorithms/minimax.hpp"
#include "../evaluations.hpp"
#include "../movegen.hpp"

namespace {

std::string square_name(int square) {
  std::string name;
  name.push_back(static_cast<char>('a' + (square % 8)));
  name.push_back(static_cast<char>('1' + (square / 8)));
  return name;
}

struct RunResult {
  size_t nodes;
  size_t leaves;
  Score value;
  ChessMove move;
};

RunResult RunOnce(int depth) {
  auto state = ChessState::initial_position();
  auto evaluate = [](const ChessState& state) {
    return WhiteEvaluation(state);
  };
  MinimaxSearch<ChessState, decltype(evaluate)> search(state, depth, evaluate);

  const ChessMove move = search.Search();
  return RunResult{
      .nodes = search.NodesVisitedCount(),
      .leaves = search.LeafNodesCount(),
      .value = search.BestValue(),
      .move = move,
  };
}

}  // namespace

int main(int argc, char* argv[]) {
  int max_depth = 5;
  if (argc > 1) {
    max_depth = std::stoi(argv[1]);
  }

  size_t previous_nodes = 1;

  for (int depth = 1; depth <= max_depth; ++depth) {
    const RunResult result = RunOnce(depth);
    const double ebf = depth == 1 ? static_cast<double>(result.leaves)
                                  : static_cast<double>(result.nodes) /
                                        static_cast<double>(previous_nodes);
    previous_nodes = result.nodes;

    std::println(
        "minimax({})={} leaves, {} nodes, EBF={:.2f}, value={:.2f}, "
        "move={}{}",
        depth, result.leaves, result.nodes, ebf, result.value,
        square_name(result.move.from), square_name(result.move.to));
  }

  return 0;
}
