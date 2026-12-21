#include <array>
#include <chrono>
#include <cstddef>
#include <print>
#include <string>

#include "../../algorithms/minimax.hpp"
#include "movegen.hpp"

namespace {

std::string square_name(int square) {
  std::string name;
  name.push_back(static_cast<char>('a' + (square % 8)));
  name.push_back(static_cast<char>('1' + (square / 8)));
  return name;
}

}  // namespace

int main() {
  auto simple_heuristic = [](const ChessMove& move) -> Score {
    constexpr std::array<Score, 7> kMaterialValues = {0, 200, 9, 5, 3, 3, 1};
    const Score material = kMaterialValues[static_cast<size_t>(move.captured)];
    const Score positional = 0.01 * static_cast<Score>(move.to - move.from);
    return material + positional;
  };

  for (int depth = 1; depth <= 5; ++depth) {
    auto state = ChessState::initial_position();
    MinimaxSearch<ChessState> search(state, depth, simple_heuristic);

    auto start = std::chrono::steady_clock::now();
    const ChessMove move = search.Search();
    auto end = std::chrono::steady_clock::now();
    double secs = std::chrono::duration<double>(end - start).count();

    const size_t leaves = search.LeafNodesCount();
    double throughput = static_cast<double>(leaves) / secs / 1e6;

    std::println("minimax({})={} leaves, value={:.2f}, move={}{}", depth,
                 leaves, search.BestValue(), square_name(move.from),
                 square_name(move.to));
    std::println("  {:.1f} M leaves/s ({:.3f} s)", throughput, secs);
    std::println("");
  }

  return 0;
}
