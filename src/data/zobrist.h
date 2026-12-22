#pragma once

#include <Types.h>
#include <enumArray.h>

#include <cstdint>

class Board;

struct ZobristKeys {
    // pieceKeys[2][6][64] <-> colour, piece, location
    EnumArray<EnumArray<uint64_t[64], Piece, PieceCount>, Colour, 2> pieceKeys = {};
    uint64_t castlingKeys[16] = {0ULL};
    uint64_t enPassantKeys[9] = {0ULL};
    uint64_t sideKey = {0ULL};
};

const ZobristKeys& getZobristKeys();
uint64_t generateFullHash(Board& board);
