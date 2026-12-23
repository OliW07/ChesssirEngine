#include <cstdint>

#include "Types.h"
#include "board.h"
#include "evaluate.h"
#include "precompute.h"
#include "zobrist.h"

extern ZobristKeys Zobrist;

void Board::makeMove(Move move) {
    if (move.nullMove)
        return;

    history[historyIndex].halfMoveClock = state.halfMoveClock;
    history[historyIndex].enPassantLoc = state.enPassantSquare;
    history[historyIndex].castlingRights = state.castlingRights;
    history[historyIndex].capturedPiece = Piece::None;
    history[historyIndex].enPassantCapture = false;
    history[historyIndex].promotion = false;
    history[historyIndex].zhash = state.zhash;

    state.zhash ^= getZobristKeys().sideKey;
    if (state.enPassantSquare != -1)
        state.zhash ^= getZobristKeys().enPassantKeys[convertLocationToColumns(state.enPassantSquare)];

    Piece pieceType = getPiece(move.from);
    bool isWhite = getColour(move.from) == Colour::White;
    Colour colour = isWhite ? Colour::White : Colour::Black;

    uint64_t* pieceBitBoard = getBitBoardFromPiece(pieceType, colour);

    if ((1ULL << move.to) & state.occupancy(Colour::Both)) {
        handleCapture(move.from, move.to, colour);
    }

    else if (pieceType == Piece::Pawn && move.to == state.enPassantSquare && state.enPassantSquare != -1) {
        handleEnpassant(move.from, move.to, colour);
    }

    uint64_t moveMask = (1ULL << move.to) | (1ULL << move.from);

    *pieceBitBoard ^= moveMask;
    state.bitboards(Colour::Both, pieceType) ^= moveMask;

    state.mailBox[move.to] = convertPieceToBinary(pieceType, colour);
    state.mailBox[move.from] = 0;

    state.pieceList.movePiece(move.to, move.from, (Colour)isWhite);

    state.zhash ^= getZobristKeys().pieceKeys[colour][pieceType][move.to];
    state.zhash ^= getZobristKeys().pieceKeys[colour][pieceType][move.from];

    // TODO: board should be tracking the current game progression, not hardcoding this shit
    eval += evaluatePieceSquare(pieceType, move.to, colour, GameProgression::Early);
    eval -= evaluatePieceSquare(pieceType, move.from, colour, GameProgression::Early);

    if (pieceType == Piece::Pawn) {
        handlePawnMove(move.from, move.to, colour, move.promotionPiece, *pieceBitBoard);

    } else {
        state.enPassantSquare = -1;
    }

    if ((pieceType == Piece::King || pieceType == Piece::Rook) && state.castlingRights > 0) {
        updateCastlingRights(move.from, colour, pieceType);
    }

    // If castling, move the rook

    if (pieceType == Piece::King &&
        (abs(convertLocationToColumns(move.to) - convertLocationToColumns(move.from)) > 1)) {
        handleRookCastle(move.to);
    }

    state.occupancy(colour) ^= (1ULL << move.to);
    state.occupancy(colour) ^= (1ULL << move.from);
    state.occupancy(Colour::Both) ^= (1ULL << move.from);
    state.occupancy(Colour::Both) |= (1ULL << move.to);

    if (state.whiteToMove != state.whiteStarts)
        state.fullMoveClock++;
    state.halfMoveClock++;

    state.whiteToMove = !state.whiteToMove;

    historyIndex++;
}

void Board::unmakeMove(Move move) {
    state.whiteToMove = !state.whiteToMove;
    state.zhash ^= getZobristKeys().sideKey;

    historyIndex--;

    SavedData restored = history[historyIndex];

    Piece pieceType = restored.promotion ? Piece::Pawn : getPiece(move.to);
    bool isWhite = state.whiteToMove;
    Colour colour = isWhite ? Colour::White : Colour::Black;
    Colour enemyColour = isWhite ? Colour::Black : Colour::White;

    uint64_t* pieceBitBoard = getBitBoardFromPiece(pieceType, colour);

    if (restored.promotion) {
        // We need to replace the phantom pawn as when we XOR pawn bitboard later with no pawn there, one appears

        uint64_t newPieceMask = (1ULL << move.to);
        *pieceBitBoard ^= newPieceMask;

        // Remove the promoted piece
        // Fix this slop
        Piece promotionType = getPiece(move.to);
        uint64_t* promotedPieceBitBoard = getBitBoardFromPiece(promotionType, colour);
        *promotedPieceBitBoard ^= newPieceMask;
        state.bitboards(Colour::Both, promotionType) ^= newPieceMask;
        state.bitboards(Colour::Both, Piece::Pawn) ^= newPieceMask;
        state.zhash ^= getZobristKeys().pieceKeys[colour][Piece::Pawn][move.to];
        state.zhash ^= getZobristKeys().pieceKeys[colour][promotionType][move.to];

        eval -= isWhite ? PieceValues[promotionType] : -PieceValues[promotionType];
        eval += isWhite ? PieceValues[Piece::Pawn] : -PieceValues[Piece::Pawn];

        // TODO: bleugh
        eval -= evaluatePieceSquare(promotionType, move.to, colour, GameProgression::Early);
        // Add back on where the pawn is, as later this will be subtracted, which is incorrect for pawn promotions
        eval += evaluatePieceSquare(Piece::Pawn, move.to, colour, GameProgression::Early);
    }
    // XOR old hash data out
    if (state.enPassantSquare != -1) {
        state.zhash ^= getZobristKeys().enPassantKeys[convertLocationToColumns(state.enPassantSquare)];
    }
    state.zhash ^= getZobristKeys().castlingKeys[state.castlingRights];

    state.castlingRights = restored.castlingRights;
    state.enPassantSquare = restored.enPassantLoc;
    state.halfMoveClock = restored.halfMoveClock;

    // XOR new hash data in
    state.zhash ^= getZobristKeys().castlingKeys[restored.castlingRights];
    if (restored.enPassantLoc != -1) {
        state.zhash ^= getZobristKeys().enPassantKeys[convertLocationToColumns(restored.enPassantLoc)];
    }

    if (pieceType == Piece::King &&
        (abs(convertLocationToColumns(move.to) - convertLocationToColumns(move.from)) > 1)) {
        unmakeRookCastle(move);
    }

    uint64_t moveMask = (1ULL << move.to) | (1ULL << move.from);

    *pieceBitBoard ^= moveMask;
    state.bitboards(Colour::Both, pieceType) ^= moveMask;

    state.mailBox[move.from] = convertPieceToBinary(pieceType, colour);
    state.mailBox[move.to] = 0;

    state.pieceList.movePiece(move.from, move.to, colour);

    state.occupancy(colour) ^= moveMask;
    state.occupancy(Colour::Both) ^= moveMask;

    state.zhash ^= getZobristKeys().pieceKeys[colour][pieceType][move.to];
    state.zhash ^= getZobristKeys().pieceKeys[colour][pieceType][move.from];

    eval += evaluatePieceSquare(pieceType, move.from, colour, GameProgression::Early);
    eval -= evaluatePieceSquare(pieceType, move.to, colour, GameProgression::Early);

    if (restored.enPassantCapture) {
        int capturedPawnPos = isWhite ? move.to - 8 : move.to + 8;

        uint64_t pawnMask = (1ULL << capturedPawnPos);
        // Add the pawn back
        uint64_t* capturedBitBoard = getBitBoardFromPiece(Piece::Pawn, !colour);
        *capturedBitBoard ^= pawnMask;

        eval -= (isWhite ? PieceValues[Piece::Pawn] : -PieceValues[Piece::Pawn]);

        eval += evaluatePieceSquare(Piece::Pawn, capturedPawnPos, !colour, GameProgression::Early);

        state.occupancy(enemyColour) ^= pawnMask;
        state.occupancy(Colour::Both) ^= pawnMask;

        state.bitboards(Colour::Both, Piece::Pawn) ^= pawnMask;
        state.zhash ^= getZobristKeys().pieceKeys[!colour][Piece::Pawn][capturedPawnPos];

        state.mailBox[capturedPawnPos] = convertPieceToBinary(Piece::Pawn, !colour);
        state.pieceList.addPiece(capturedPawnPos, (Colour)!colour);

    } else if (restored.capturedPiece != Piece::None) {
        uint64_t* capturedBitBoard = getBitBoardFromPiece(restored.capturedPiece, !colour);
        uint64_t capturedMask = (1ULL << move.to);

        *capturedBitBoard ^= capturedMask;

        state.occupancy(enemyColour) ^= capturedMask;
        state.occupancy(Colour::Both) ^= capturedMask;

        state.bitboards(Colour::Both, restored.capturedPiece) ^= capturedMask;
        state.zhash ^= getZobristKeys().pieceKeys[!colour][restored.capturedPiece][move.to];

        state.mailBox[move.to] = convertPieceToBinary(restored.capturedPiece, !colour);
        state.pieceList.addPiece(move.to, (Colour)!colour);

        eval -= (isWhite ? PieceValues[restored.capturedPiece] : -PieceValues[restored.capturedPiece]);
        eval += evaluatePieceSquare(restored.capturedPiece, move.to, !colour, GameProgression::Early);
    }

    if (state.whiteToMove != state.whiteStarts)
        state.fullMoveClock--;
}

void Board::handleCapture(int from, int to, Colour colour) {
    // Capturing a piece

    Piece capturedPiece = (Piece)getPieceEnum(to);

    if (capturedPiece == Piece::Rook && state.castlingRights > 0) {
        // XOR the old castlingRights
        state.zhash ^= getZobristKeys().castlingKeys[state.castlingRights];
        switch (to) {
            case (0):
                state.castlingRights &= ~4;
                break;
            case (7):
                state.castlingRights &= ~8;
                break;
            case (56):
                state.castlingRights &= ~1;
                break;
            case (63):
                state.castlingRights &= ~2;
        }

        // XOR the new castlingRights
        state.zhash ^= getZobristKeys().castlingKeys[state.castlingRights];
    }

    // Caputuring an enemy piece increases your sides eval
    eval += (colour == Colour::White ? PieceValues[capturedPiece] : -PieceValues[capturedPiece]);
    eval -= evaluatePieceSquare(capturedPiece, to, !colour, GameProgression::Early);

    uint64_t* capturedBitBoard = getBitBoardFromPiece(capturedPiece, !colour);
    uint64_t capturedMask = (1ULL << to);

    Colour enemyColour = colour == Colour::White ? Colour::Black : Colour::White;

    // Toggle off the captured piece
    *capturedBitBoard ^= capturedMask;
    state.occupancy(enemyColour) ^= capturedMask;
    state.mailBox[to] = convertPieceToBinary(capturedPiece, colour);
    state.pieceList.removePiece(to, (Colour)!colour);

    state.bitboards(Colour::Both, capturedPiece) ^= capturedMask;

    state.zhash ^= getZobristKeys().pieceKeys[!colour][capturedPiece][to];

    state.halfMoveClock = -1;

    history[historyIndex].capturedPiece = capturedPiece;
}

void Board::handleEnpassant(int from, int to, Colour colour) {
    uint64_t* capturedBitBoard = getBitBoardFromPiece(Piece::Pawn, !colour);
    const bool isWhite = colour == Colour::White;
    int capturePos = isWhite ? to - 8 : to + 8;
    uint64_t captureMask = 1ULL << capturePos;

    eval += isWhite ? PieceValues[Piece::Pawn] : -PieceValues[Piece::Pawn];
    eval -= evaluatePieceSquare(Piece::Pawn, capturePos, !colour, GameProgression::Early);

    Colour enemyColour = isWhite ? Colour::Black : Colour::White;
    *capturedBitBoard ^= captureMask;
    state.occupancy(enemyColour) ^= captureMask;
    state.occupancy(Colour::Both) ^= captureMask;
    state.bitboards(Colour::Both, Piece::Pawn) ^= captureMask;
    state.mailBox[capturePos] = 0;
    state.zhash ^= getZobristKeys().pieceKeys[!colour][Piece::Pawn][capturePos];
    state.pieceList.removePiece(capturePos, (Colour)!colour);
    state.halfMoveClock = -1;
    history[historyIndex].capturedPiece = Piece::Pawn;
    history[historyIndex].enPassantCapture = true;
}

void Board::updateCastlingRights(int from, Colour colour, Piece pieceType) {
    uint8_t oldRights = state.castlingRights;
    bool changedRights = false;

    if (colour == Colour::White) {
        if ((pieceType == Piece::Rook && from == 0) || pieceType == Piece::King) {
            state.castlingRights &= ~4;
            changedRights = true;
        }

        if ((pieceType == Piece::Rook && from == 7) || pieceType == Piece::King) {
            state.castlingRights &= ~8;
            changedRights = true;
        }

    }

    else {
        if ((pieceType == Piece::Rook && from == 63) || pieceType == Piece::King) {
            state.castlingRights &= ~2;
            changedRights = true;
        }

        if ((pieceType == Piece::Rook && from == 56) || pieceType == Piece::King) {
            state.castlingRights &= ~1;
            changedRights = true;
        }
    }

    if (changedRights) {
        state.zhash ^= (getZobristKeys().castlingKeys[oldRights] ^ getZobristKeys().castlingKeys[state.castlingRights]);
    }
}

void Board::handlePawnMove(int from, int to, Colour colour, Piece promotionPiece, uint64_t& pawnBitBoard) {
    const bool isWhite = colour == Colour::White;
    if (abs(convertLocationToRows(from) - convertLocationToRows(to)) == 2) {
        // Set the enpassant square
        state.enPassantSquare = isWhite ? from + 8 : from - 8;
        state.zhash ^= getZobristKeys().enPassantKeys[convertLocationToColumns(state.enPassantSquare)];

    } else {
        state.enPassantSquare = -1;
    }

    if ((isWhite && convertLocationToRows(to) == 7) || (!isWhite && convertLocationToRows(to) == 0)) {
        // Pawn promotes
        uint64_t* newPieceBitBoard = getBitBoardFromPiece(promotionPiece, colour);
        uint64_t newPieceMask = (1ULL << to);
        *newPieceBitBoard |= newPieceMask;
        pawnBitBoard ^= newPieceMask;
        state.bitboards(Colour::Both, promotionPiece) ^= newPieceMask;
        state.bitboards(Colour::Both, Piece::Pawn) ^= newPieceMask;
        state.mailBox[to] = convertPieceToBinary(promotionPiece, colour);
        // Toggle on promotion piece hash, toggle off pawn hash, as the makeMove will toggle it on later, so this
        // cancels out and ensures no pawn remains on the backrank.
        state.zhash ^= getZobristKeys().pieceKeys[colour][promotionPiece][to];
        state.zhash ^= getZobristKeys().pieceKeys[colour][Piece::Pawn][to];

        eval += isWhite ? PieceValues[promotionPiece] : -PieceValues[promotionPiece];
        eval -= isWhite ? PieceValues[Piece::Pawn] : -PieceValues[Piece::Pawn];

        eval += evaluatePieceSquare(promotionPiece, to, colour, GameProgression::Early);
        // Minus where pawn was going to, because the main make move will auto add it
        eval -= evaluatePieceSquare(Piece::Pawn, to, colour, GameProgression::Early);

        // Dont need to change piecelist as the location of the promotion piece is the same as where the pawn just moved
        // to.

        history[historyIndex].promotion = true;
    }
    state.halfMoveClock = -1;
}

void Board::handleRookCastle(int newKingLoc) {
    Colour rookColour;
    int to;
    int from;

    switch (newKingLoc) {
        case (2):

            rookColour = Colour::White;
            to = 3;
            from = 0;

            break;

        case (6):

            rookColour = Colour::White;
            to = 5;
            from = 7;

            break;

        case (58):

            rookColour = Colour::Black;
            to = 59;
            from = 56;

            break;

        case (62):

            rookColour = Colour::Black;
            to = 61;
            from = 63;

            break;

        default:
            throw std::runtime_error("Error, the king is making an illegal move");
    }

    uint64_t rookMoveMask = (1ULL << from) | (1ULL << to);
    state.bitboards(rookColour, Piece::Rook) ^= rookMoveMask;

    state.occupancy(rookColour) ^= rookMoveMask;
    state.occupancy(Colour::Both) ^= rookMoveMask;
    state.bitboards(Colour::Both, Piece::Rook) ^= rookMoveMask;

    state.mailBox[to] = rookColour == Colour::White ? int(Piece::Rook) : int(Piece::Rook) + 8;
    state.mailBox[from] = 0;

    state.zhash ^= (getZobristKeys().pieceKeys[rookColour][Piece::Rook][from] ^
                    getZobristKeys().pieceKeys[rookColour][Piece::Rook][to]);

    state.pieceList.movePiece(to, from, rookColour);

    eval += evaluatePieceSquare(Piece::Rook, to, rookColour, GameProgression::Early);
    eval -= evaluatePieceSquare(Piece::Rook, from, rookColour, GameProgression::Early);
}

void Board::unmakeRookCastle(Move move) {
    Colour rookColour;
    int to;
    int from;

    switch (move.to) {
        case (2):

            rookColour = Colour::White;
            to = 0;
            from = 3;

            break;

        case (6):

            rookColour = Colour::White;
            to = 7;
            from = 5;

            break;

        case (58):

            rookColour = Colour::Black;
            to = 56;
            from = 59;

            break;

        case (62):

            rookColour = Colour::Black;
            to = 63;
            from = 61;

            break;

        default:
            throw std::runtime_error("Error, the king is making an illegal move");
    }

    uint64_t rookMoveMask = (1ULL << to) | (1ULL << from);

    state.bitboards(rookColour, Piece::Rook) ^= rookMoveMask;

    state.occupancy(rookColour) ^= rookMoveMask;
    state.occupancy(Colour::Both) ^= rookMoveMask;
    state.bitboards(Colour::Both, Piece::Rook) ^= rookMoveMask;

    state.mailBox[to] = rookColour == Colour::White ? int(Piece::Rook) : int(Piece::Rook) + 8;
    state.mailBox[from] = 0;

    state.zhash ^= (getZobristKeys().pieceKeys[rookColour][Piece::Rook][to] ^
                    getZobristKeys().pieceKeys[rookColour][Piece::Rook][from]);

    state.pieceList.movePiece(to, from, rookColour);

    eval += evaluatePieceSquare(Piece::Rook, to, rookColour, GameProgression::Early);
    eval -= evaluatePieceSquare(Piece::Rook, from, rookColour, GameProgression::Early);
}
