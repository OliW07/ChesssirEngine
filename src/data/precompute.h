#pragma once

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

constexpr std::array<int, 64> pawnPieceSquares = {0,  0,  0,   0,  0,  0,   0,  0,  5,  10, 10, -20, -20, 10, 10, 5,
                                                  5,  -5, -10, 0,  0,  -10, -5, 5,  0,  0,  0,  20,  20,  0,  0,  0,
                                                  5,  5,  10,  25, 25, 10,  5,  5,  10, 10, 20, 30,  30,  20, 10, 10,
                                                  50, 50, 50,  50, 50, 50,  50, 50, 0,  0,  0,  0,   0,   0,  0,  0};

constexpr std::array<int, 64> knightPieceSquares = {
    -50, -40, -30, -30, -30, -30, -40, -50, -40, -20, 0,   5,   5,   0,   -20, -40, -30, 5,   10,  15, 15, 10,
    5,   -30, -30, 0,   15,  20,  20,  15,  0,   -30, -30, 5,   15,  20,  20,  15,  5,   -30, -30, 0,  10, 15,
    15,  10,  0,   -30, -40, -20, 0,   0,   0,   0,   -20, -40, -50, -40, -30, -30, -30, -30, -40, -50};

constexpr std::array<int, 64> bishopPieceSquares = {
    -20, -10, -10, -10, -10, -10, -10, -20, -10, 5,   0,   0,   0,   0,   5,   -10, -10, 10,  10,  10, 10, 10,
    10,  -10, -10, 0,   10,  10,  10,  10,  0,   -10, -10, 5,   5,   10,  10,  5,   5,   -10, -10, 0,  5,  10,
    10,  5,   0,   -10, -10, 0,   0,   0,   0,   0,   0,   -10, -20, -10, -10, -10, -10, -10, -10, -20};

constexpr std::array<int, 64> rookPieceSquares = {
    0,  0, 0, 5, 5, 0, 0, 0,  -5, 0, 0, 0, 0, 0, 0, -5, -5, 0,  0,  0,  0,  0,  0,  -5, -5, 0, 0, 0, 0, 0, 0, -5,
    -5, 0, 0, 0, 0, 0, 0, -5, -5, 0, 0, 0, 0, 0, 0, -5, 5,  10, 10, 10, 10, 10, 10, 5,  0,  0, 0, 0, 0, 0, 0, 0};

constexpr std::array<int, 64> queenPieceSquares = {
    -20, -10, -10, -5,  -5,  -10, -10, -20, -10, 0,  5,  0,   0,   0,   0,   -10, -10, 5,   5,   5,  5, 5,
    0,   -10, 0,   0,   5,   5,   5,   5,   0,   -5, -5, 0,   5,   5,   5,   5,   0,   -5,  -10, 0,  5, 5,
    5,   5,   0,   -10, -10, 0,   0,   0,   0,   0,  0,  -10, -20, -10, -10, -5,  -5,  -10, -10, -20};

constexpr std::array<int, 64> kingMiddlePieceSquares = {
    20,  30,  10,  0,   0,   10,  30,  20,  20,  20,  0,   0,   0,   0,   20,  20,  -10, -20, -20, -20, -20, -20,
    -20, -10, -20, -30, -30, -40, -40, -30, -30, -20, -30, -40, -40, -50, -50, -40, -40, -30, -30, -40, -40, -50,
    -50, -40, -40, -30, -30, -40, -40, -50, -50, -40, -40, -30, -30, -40, -40, -50, -50, -40, -40, -30};

constexpr std::array<int, 64> kingEndPieceSquares = {
    -50, -30, -30, -30, -30, -30, -30, -50, -30, -30, 0,   0,   0,   0,   -30, -30, -30, -10, 20,  30,  30, 20,
    -10, -30, -30, -10, 30,  40,  40,  30,  -10, -30, -30, -10, 30,  40,  40,  30,  -10, -30, -30, -10, 20, 30,
    30,  20,  -10, -30, -30, -20, -10, 0,   0,   -10, -20, -30, -50, -40, -30, -20, -20, -30, -40, -50};

constexpr std::array<uint64_t, 8> rankMasks = {0x00000000000000FF, 0x000000000000FF00, 0x0000000000FF0000,
                                               0x00000000FF000000, 0x000000FF00000000, 0x0000FF0000000000,
                                               0x00FF000000000000, 0xFF00000000000000};
}  // namespace precomputedData

constexpr int mirrorSquare(int square) {
    return square ^ 56;
}

void precomputeBitBoardMoves();

inline int evaluatePieceSquare(Piece pieceType, int square, Colour colour, bool isEndgame = false) {
    // TODO: this is utter slop, use Enum Array and ditch isEndgame bullshit for a spectrum weighting
    int value = 0;
    const bool isWhite = colour == Colour::White;
    int tableSquare = isWhite ? square : mirrorSquare(square);

    switch (pieceType) {
        case Piece::Pawn:
            value = precomputedData::pawnPieceSquares[tableSquare];
            break;
        case Piece::Bishop:
            value = precomputedData::bishopPieceSquares[tableSquare];
            break;
        case Piece::Knight:
            value = precomputedData::knightPieceSquares[tableSquare];
            break;
        case Piece::Rook:
            value = precomputedData::rookPieceSquares[tableSquare];
            break;
        case Piece::Queen:
            value = precomputedData::queenPieceSquares[tableSquare];
            break;
        case Piece::King:
            value = isEndgame ? precomputedData::kingEndPieceSquares[tableSquare]
                              : precomputedData::kingMiddlePieceSquares[tableSquare];
            break;
        case Piece::None:
            value = 0;
    }

    return isWhite ? value : -value;
}
