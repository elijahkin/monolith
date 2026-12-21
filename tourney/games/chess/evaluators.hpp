#pragma once

#include <array>
#include <bit>
#include <cstddef>

#include "movegen.hpp"

// Scores the position from White's perspective using material values plus a
// small bonus for occupying the four central squares.
struct WhiteEvaluator {
  double operator()(const ChessState& state) const {
    constexpr std::array<double, 7> kMaterialValues = {0, 1, 3, 3, 5, 9, 0};
    constexpr ChessState::Bitboard kCenterSquares =
        (ChessState::Bitboard{1} << 27) | (ChessState::Bitboard{1} << 28) |
        (ChessState::Bitboard{1} << 35) | (ChessState::Bitboard{1} << 36);
    constexpr double kCenterBonus = 0.01;

    double score = 0;
    for (size_t i = 1; i < kMaterialValues.size(); ++i) {
      const PieceType type = static_cast<PieceType>(i);
      const int count_diff = std::popcount(state.piece_bitboard(type, true)) -
                             std::popcount(state.piece_bitboard(type, false));
      score += kMaterialValues[i] * static_cast<double>(count_diff);
    }
    const int center_diff =
        std::popcount(state.color_bitboard(true) & kCenterSquares) -
        std::popcount(state.color_bitboard(false) & kCenterSquares);
    score += kCenterBonus * static_cast<double>(center_diff);
    return score;
  }
};

// Scores the position from Black's perspective.
struct BlackEvaluator {
  double operator()(const ChessState& state) const {
    return -WhiteEvaluator{}(state);
  }
};
