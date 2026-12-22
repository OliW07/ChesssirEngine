#include "debug.h"

#include <algorithm>
#include <bitset>
#include <cstdint>
#include <iostream>

#include "Types.h"

void visualiseBitBoard(const uint64_t& bitBoard) {
    std::bitset<64> boardBitSet(bitBoard);
    std::string bitString = boardBitSet.to_string();

    std::cout << "\n";

    for (int i = 0; i < 8; i++) {
        std::string ss = bitString.substr(8 * i, 8);

        std::reverse(ss.begin(), ss.end());

        for (char c : ss) {
            std::cout << c << " ";
        }

        std::cout << "\n";
    }

    std::cout << "\n";
}

void visualiseGraphicBoard(BoardState state) {
    char temp;

    std::cout << "\n";

    for (int rows = 7; rows >= 0; rows--) {
        for (int columns = 0; columns < 8; columns++) {
            Square square = 8 * rows + columns;

            // At each location, check all possible piece and if present add to array

            bool whitePawn = state.bitboards(Colour::White, Piece::Pawn) & (1ULL << square),
                 whiteBishop = state.bitboards(Colour::White, Piece::Bishop) & (1ULL << square),
                 whiteKnight = state.bitboards(Colour::White, Piece::Knight) & (1ULL << square),
                 whiteRook = state.bitboards(Colour::White, Piece::Rook) & (1ULL << square),
                 whiteKing = state.bitboards(Colour::White, Piece::King) & (1ULL << square),
                 whiteQueen = state.bitboards(Colour::White, Piece::Queen) & (1ULL << square),
                 blackPawn = state.bitboards(Colour::Black, Piece::Pawn) & (1ULL << square),
                 blackBishop = state.bitboards(Colour::Black, Piece::Bishop) & (1ULL << square),
                 blackKnight = state.bitboards(Colour::Black, Piece::Knight) & (1ULL << square),
                 blackRook = state.bitboards(Colour::Black, Piece::Rook) & (1ULL << square),
                 blackKing = state.bitboards(Colour::Black, Piece::King) & (1ULL << square),
                 blackQueen = state.bitboards(Colour::Black, Piece::Queen) & (1ULL << square);

            if (whitePawn)
                temp = 'P';
            else if (whiteBishop)
                temp = 'B';
            else if (whiteKnight)
                temp = 'N';
            else if (whiteRook)
                temp = 'R';
            else if (whiteQueen)
                temp = 'Q';
            else if (whiteKing)
                temp = 'K';
            else if (blackPawn)
                temp = 'p';
            else if (blackKnight)
                temp = 'n';
            else if (blackBishop)
                temp = 'b';
            else if (blackQueen)
                temp = 'q';
            else if (blackKing)
                temp = 'k';
            else if (blackRook)
                temp = 'r';
            else
                temp = '-';

            std::cout << temp << "   ";
        }

        std::cout << "\n\n";
    }

    std::cout << "\n";
}
