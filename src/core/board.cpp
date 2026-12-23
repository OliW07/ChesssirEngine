#include "board.h"

#include <algorithm>
#include <bit>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <utility>

#include "Types.h"
#include "bitops.h"
#include "evaluate.h"
#include "fenHelper.h"
#include "precompute.h"
#include "zobrist.h"

using namespace precomputedData;
using namespace ChessEngine::Utils;

void Board::init() {
    precomputeBitBoardMoves();
}

uint64_t Board::getFriendlyPieces(Square square) {
    return state.occupancy(getColour(square));
}

uint64_t Board::getKingLocation(Colour colour) {
    return ctz64(state.bitboards(colour, Piece::King));
}

uint64_t Board::getEnemyPieces(Square square) {
    return state.occupancy(invertColour(getColour(square)));
}

uint64_t Board::getRay(Square square1, Square square2) {
    RaysDirection direction = squaresToDirection(square1, square2);

    uint64_t ray = rays[direction][square1];

    ray &= ~rays[direction][square2];

    return ray;
}

uint64_t* Board::getBitBoardFromPiece(Piece pieceType, Colour colour) {
    uint64_t* pieceBitBoard = nullptr;
    return &state.bitboards(colour, pieceType);
}

void Board::resetPosition() {
    BoardState newState;
    state = newState;

    enginePlaysWhite = false;
    historyIndex = 0;

    for (int i = 0; i < 2048; i++) {
        history[i] = SavedData{};
    }
}

std::underlying_type_t<Piece> Board::getPieceEnum(Square square) {
    // Toggle off the colour of piece, to get left with the enum
    return state.mailBox[square] & ~8;
}

Piece Board::getPiece(Square square) {
    return static_cast<Piece>(getPieceEnum(square));
}

int Board::getFirstBlocker(Square square, RaysDirection direction) {
    uint64_t blockers = rays[direction][square] & (state.occupancy(Colour::White) | state.occupancy(Colour::Black));

    if (!blockers)
        return -1;

    if (direction == RaysDirection::North || direction == RaysDirection::East ||
        direction == RaysDirection::NorthEast || direction == RaysDirection::NorthWest)
        return ctz64(blockers);

    return 63 - clz64(blockers);
}

void Game::setPosition(std::string fen, MoveList moves) {
    parseFenString(fen, board.state);

    board.state.zhash = generateFullHash(board);

    for (const auto& move : moves) {
        board.makeMove(move);
    }

    board.enginePlaysWhite = board.state.whiteToMove;

    setFullEval(board);
}

Colour Board::getColour(Square square) {
    if ((1ULL << square) & state.occupancy(Colour::White)) {
        return Colour::White;
    }
    return Colour::Black;
}

bool Board::isSquareEmpty(Square square) {
    uint64_t target = 1ULL << square;

    uint64_t allPieces = state.occupancy(Colour::White) | state.occupancy(Colour::Black);

    return !(target & allPieces);
}

bool Game::isDraw() {
    return isTwoFoldRepition() || isInsufficientMaterial() || isFiftyMoveLimit();
}

bool Game::isTwoFoldRepition() {
    int maxHistoryDepth = std::max(0, board.historyIndex - board.state.halfMoveClock);

    // Start at the last index of the same side to move, only look at the same colour to move as we are checking for
    // duplicates
    for (int i = board.historyIndex - 2; i >= maxHistoryDepth; i -= 2) {
        if (board.state.zhash == board.history[i].zhash)
            return true;
    }

    return false;
}

bool Game::isInsufficientMaterial() {
    if (board.state.bitboards(Colour::Both, Piece::Queen) | board.state.bitboards(Colour::Both, Piece::Rook) |
        board.state.bitboards(Colour::Both, Piece::Pawn)) {
        return false;
    }

    int whiteKnights = std::popcount(board.state.bitboards(Colour::White, Piece::Knight));
    int blackKnights = std::popcount(board.state.bitboards(Colour::Black, Piece::Knight));
    int whiteBishops = std::popcount(board.state.bitboards(Colour::White, Piece::Bishop));
    int blackBishops = std::popcount(board.state.bitboards(Colour::Black, Piece::Bishop));

    int whiteMinors = whiteKnights + whiteBishops;
    int blackMinors = blackKnights + blackBishops;
    int totalMinors = whiteMinors + blackMinors;

    if (totalMinors < 2)
        return true;

    if (totalMinors == 2) {
        if (whiteKnights == 1 && blackKnights == 1) {
            return true;
        }

        if (whiteBishops == 1 && blackBishops == 1) {
            int whiteBLoc = ctz64(board.state.bitboards(Colour::White, Piece::Bishop));
            int blackBLoc = ctz64(board.state.bitboards(Colour::Black, Piece::Bishop));

            Colour whiteBColor = getSquareColour(whiteBLoc);
            Colour blackBColor = getSquareColour(blackBLoc);

            // Draw only if bishops are on the same color
            return (whiteBColor == blackBColor);
        }
    }

    // Only a draw if the side with the knights is playing against a lone King.
    if (whiteMinors == 2 && whiteKnights == 2 && blackMinors == 0)
        return true;
    if (blackMinors == 2 && blackKnights == 2 && whiteMinors == 0)
        return true;

    return false;
}

bool Game::isFiftyMoveLimit() {
    return (board.state.halfMoveClock >= 50);
}

bool Board::isCapture(Move& move) {
    return (state.occupancy(Colour::Both) & (1ULL << move.to));
}

int Board::scoreMove(Move& move) {
    if (isCapture(move)) {
        return (10 * PieceValues[getPiece(move.to)]) - PieceValues[getPiece(move.from)];
    }
    return 0;
}
