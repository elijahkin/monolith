#include <chrono>
#include <cstddef>
#include <print>
#include <string>

#include "../../../algorithms/perft.hpp"
#include "../movegen.hpp"

int main(int argc, char* argv[]) {
  size_t max_depth = 6;
  if (argc > 1) {
    max_depth = static_cast<size_t>(std::stoi(argv[1]));
  }

  auto state = ChessState::initial_position();
  PerftSearch<ChessState> perft(state);

  for (size_t depth = 1; depth <= max_depth; ++depth) {
    state = ChessState::initial_position();
    auto start = std::chrono::steady_clock::now();
    size_t nodes = perft.search(depth);
    auto end = std::chrono::steady_clock::now();
    double secs = std::chrono::duration<double>(end - start).count();
    double throughput = nodes / secs / 1e6;

    std::println("perft({})={}", depth, nodes);
    std::println("  {:.0f} M nodes/s ({:.3f} s)", throughput, secs);
    std::println("");
  }

  return 0;
}
