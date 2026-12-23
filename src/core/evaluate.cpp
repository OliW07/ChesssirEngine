#include "evaluate.h"

#include "Types.h"
#include "board.h"
#include "precompute.h"

int generateFullEval(Board& board) {
    int eval = 0;
    for (int i = 0; i < board.state.pieceList.pieceCount[Colour::White]; i++) {
        Square square = board.state.pieceList.list[Colour::White][i];
        Piece pieceType = board.getPiece(square);

        eval += PieceValues[pieceType];
        eval += evaluatePieceSquare(pieceType, square, Colour::White, GameProgression::Early);
    }

    for (int i = 0; i < board.state.pieceList.pieceCount[Colour::Black]; i++) {
        Square square = board.state.pieceList.list[Colour::Black][i];
        Piece pieceType = board.getPiece(square);

        eval -= PieceValues[pieceType];
        eval += evaluatePieceSquare(pieceType, square, Colour::Black, GameProgression::Early);
    }

    return eval;
}

void setFullEval(Board& board) {
    board.eval = generateFullEval(board);
}
