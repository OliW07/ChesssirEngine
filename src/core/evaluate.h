#pragma once

#include "Types.h"
#include "board.h"
#include "enumArray.h"

void setFullEval(Board& board);

int generateFullEval(Board& board);

static inline constexpr EnumArray<int, Piece, PieceCount> PieceValues = [] {
    EnumArray<int, Piece, PieceCount> values{};

    values[Piece::Pawn] = 100;
    values[Piece::Knight] = 320;
    values[Piece::Bishop] = 330;
    values[Piece::Rook] = 500;
    values[Piece::Queen] = 900;
    values[Piece::King] = 0;

    return values;
}();
