#pragma once

#include <cstdint>
#include <type_traits>

#include "Types.h"
#include "attackHandler.h"
#include "engine.h"
#include "moveGenerator.h"

struct SavedData {
    uint64_t zhash{};
    int halfMoveClock{};
    int enPassantLoc{};
    bool enPassantCapture{};
    bool promotion{};
    uint8_t castlingRights{};
    Piece capturedPiece{};
};

class Board {
    public:
    Board() { init(); };
    BoardState state;
    bool enginePlaysWhite{};
    int historyIndex = 0;
    int eval = 0;

    bool isSquareEmpty(Square square);
    bool isCheck(Colour kingColour);
    bool isCapture(Move& move);

    Colour getColour(Square square);

    uint64_t getFriendlyPieces(Square square);
    uint64_t getEnemyPieces(Square square);
    uint64_t getKingLocation(Colour colour);
    uint64_t* getBitBoardFromPiece(Piece pieceType, Colour colour);
    uint64_t getRay(Square square1, Square square2);

    static void init();
    void resetPosition();
    void makeMove(Move move);
    void unmakeMove(Move move);
    void unmakeRookCastle(Move move);
    void handleCapture(int from, int to, Colour colour);
    void handleEnpassant(int from, int to, Colour colour);
    void handlePawnMove(int from, int to, Colour colour, Piece promotionPiece, uint64_t& pawnBitBoard);
    void handleRookCastle(int newKingLoc);
    void updateCastlingRights(int from, Colour colour, Piece pieceType);
    void saveHistory();

    int scoreMove(Move& move);
    int getFirstBlocker(Square square, RaysDirection direction);

    Piece getPiece(Square square);
    std::underlying_type_t<Piece> getPieceEnum(Square square);

    SavedData history[2048] = {};
};

class Game {
    public:
    Board board;
    int ply = 0;
    MoveGenerator moveGenerator;
    AttackHandler attackHandler;
    Engine chesssir;

    Game() : moveGenerator(*this), attackHandler(*this), chesssir(*this) {};

    SearchInfo info;

    void setPosition(std::string fen, MoveList moves);
    bool isDraw();
    bool isTwoFoldRepition();
    bool isInsufficientMaterial();
    bool isFiftyMoveLimit();
};
