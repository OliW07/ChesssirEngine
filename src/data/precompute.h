#pragma once

#include <array>
#include <cstdint>

#include "Types.h"
#include "enumArray.h"

namespace precomputedData {
// TODO this is utter slop, use enum array
extern uint64_t knightMoves[64];
extern uint64_t kingMoves[64];
extern uint64_t queenMoves[64];
extern uint64_t rookMoves[64];
extern uint64_t bishopMoves[64];
extern uint64_t whitePawnMoves[64];
extern uint64_t blackPawnMoves[64];
extern uint64_t whitePawnAttacks[64];
extern uint64_t blackPawnAttacks[64];
extern EnumArray<uint64_t[64], RaysDirection, 8> rays;

using PieceSquareTable = std::array<int16_t, 64>;
using PieceSquareTables = EnumArray<PieceSquareTable, Piece, PieceCount>;
static constexpr inline EnumArray<PieceSquareTables, GameProgression, 2> pieceSquareTable = [] {
    EnumArray<PieceSquareTables, GameProgression, 2> tables{};

    tables[GameProgression::Early][Piece::Pawn] = tables[GameProgression::Late][Piece::Pawn] = {
        0,  0,  0,  0,  0,  0,  0,  0,  5,  10, 10, -20, -20, 10, 10, 5,  5, -5, -10, 0,  0,  -10,
        -5, 5,  0,  0,  0,  20, 20, 0,  0,  0,  5,  5,   10,  25, 25, 10, 5, 5,  10,  10, 20, 30,
        30, 20, 10, 10, 50, 50, 50, 50, 50, 50, 50, 50,  0,   0,  0,  0,  0, 0,  0,   0};

    tables[GameProgression::Early][Piece::Knight] = tables[GameProgression::Late][Piece::Knight] = {
        -50, -40, -30, -30, -30, -30, -40, -50, -40, -20, 0,   5,   5,   0,   -20, -40, -30, 5,   10,  15, 15, 10,
        5,   -30, -30, 0,   15,  20,  20,  15,  0,   -30, -30, 5,   15,  20,  20,  15,  5,   -30, -30, 0,  10, 15,
        15,  10,  0,   -30, -40, -20, 0,   0,   0,   0,   -20, -40, -50, -40, -30, -30, -30, -30, -40, -50};

    tables[GameProgression::Early][Piece::Bishop] = tables[GameProgression::Late][Piece::Bishop] = {
        -20, -10, -10, -10, -10, -10, -10, -20, -10, 5,   0,   0,   0,   0,   5,   -10, -10, 10,  10,  10, 10, 10,
        10,  -10, -10, 0,   10,  10,  10,  10,  0,   -10, -10, 5,   5,   10,  10,  5,   5,   -10, -10, 0,  5,  10,
        10,  5,   0,   -10, -10, 0,   0,   0,   0,   0,   0,   -10, -20, -10, -10, -10, -10, -10, -10, -20};

    tables[GameProgression::Early][Piece::Rook] = tables[GameProgression::Late][Piece::Rook] = {
        0,  0, 0, 5, 5, 0, 0, 0,  -5, 0, 0, 0, 0, 0, 0, -5, -5, 0,  0,  0,  0,  0,  0,  -5, -5, 0, 0, 0, 0, 0, 0, -5,
        -5, 0, 0, 0, 0, 0, 0, -5, -5, 0, 0, 0, 0, 0, 0, -5, 5,  10, 10, 10, 10, 10, 10, 5,  0,  0, 0, 0, 0, 0, 0, 0};

    tables[GameProgression::Early][Piece::Queen] = tables[GameProgression::Late][Piece::Queen] = {
        -20, -10, -10, -5,  -5,  -10, -10, -20, -10, 0,  5,  0,   0,   0,   0,   -10, -10, 5,   5,   5,  5, 5,
        0,   -10, 0,   0,   5,   5,   5,   5,   0,   -5, -5, 0,   5,   5,   5,   5,   0,   -5,  -10, 0,  5, 5,
        5,   5,   0,   -10, -10, 0,   0,   0,   0,   0,  0,  -10, -20, -10, -10, -5,  -5,  -10, -10, -20};

    tables[GameProgression::Early][Piece::King] = {
        20,  30,  10,  0,   0,   10,  30,  20,  20,  20,  0,   0,   0,   0,   20,  20,  -10, -20, -20, -20, -20, -20,
        -20, -10, -20, -30, -30, -40, -40, -30, -30, -20, -30, -40, -40, -50, -50, -40, -40, -30, -30, -40, -40, -50,
        -50, -40, -40, -30, -30, -40, -40, -50, -50, -40, -40, -30, -30, -40, -40, -50, -50, -40, -40, -30};

    tables[GameProgression::Late][Piece::King] = {
        -50, -30, -30, -30, -30, -30, -30, -50, -30, -30, 0,   0,   0,   0,   -30, -30, -30, -10, 20,  30,  30, 20,
        -10, -30, -30, -10, 30,  40,  40,  30,  -10, -30, -30, -10, 30,  40,  40,  30,  -10, -30, -30, -10, 20, 30,
        30,  20,  -10, -30, -30, -20, -10, 0,   0,   -10, -20, -30, -50, -40, -30, -20, -20, -30, -40, -50};

    return tables;
}();

constexpr std::array<uint64_t, 8> rankMasks = {0x00000000000000FF, 0x000000000000FF00, 0x0000000000FF0000,
                                               0x00000000FF000000, 0x000000FF00000000, 0x0000FF0000000000,
                                               0x00FF000000000000, 0xFF00000000000000};
}  // namespace precomputedData

constexpr Square mirrorSquare(int square) {
    return square ^ 56;
}

void precomputeBitBoardMoves();

inline int16_t evaluatePieceSquare(Piece pieceType, Square square, Colour colour, GameProgression progression) {
    const bool isWhite = colour == Colour::White;
    Square relativeSquare = isWhite ? square : mirrorSquare(square);

    int16_t value = precomputedData::pieceSquareTable[progression][pieceType][relativeSquare];

    return isWhite ? value : -value;
}
