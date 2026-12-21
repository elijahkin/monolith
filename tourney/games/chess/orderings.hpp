#pragma once

#include <array>
#include <cstddef>

#include "movegen.hpp"

// Orders promotions first, then captures by MVV-LVA, preserving quiet order.
struct TacticalMoveOrderer {
  void operator()(const ChessState& state, ChessMove* moves, size_t count,
                  int /*ply*/) const {
    std::array<int, ChessMove::kMaxMoves> priorities{};
    for (size_t i = 0; i < count; ++i) {
      priorities[i] = Priority(state, moves[i]);
    }

    for (size_t i = 1; i < count; ++i) {
      const ChessMove move = moves[i];
      const int priority = priorities[i];
      size_t j = i;
      while (j > 0 && priorities[j - 1] < priority) {
        moves[j] = moves[j - 1];
        priorities[j] = priorities[j - 1];
        --j;
      }
      moves[j] = move;
      priorities[j] = priority;
    }
  }

 private:
  static int Priority(const ChessState& state, const ChessMove& move) {
    constexpr std::array<int, 7> kPieceValues = {0, 100, 320, 330, 500, 900, 0};
    int priority = 0;

    if (move.promotion != PieceType::kNone) {
      priority +=
          1'000'000 + kPieceValues[static_cast<size_t>(move.promotion)] * 100;
    }

    PieceType captured = state.piece_type_at(move.to);
    if (captured == PieceType::kNone && move.piece == PieceType::kPawn &&
        (move.to % 8) != (move.from % 8)) {
      captured = PieceType::kPawn;
    }
    if (captured != PieceType::kNone) {
      const int victim = kPieceValues[static_cast<size_t>(captured)];
      const int attacker = kPieceValues[static_cast<size_t>(move.piece)];
      priority += 100'000 + (victim * 10) - attacker;
    }
    return priority;
  }
};
