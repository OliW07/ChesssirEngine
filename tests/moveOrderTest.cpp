#include <board.h>
#include <gtest/gtest.h>
#include <moveGenerator.h>

TEST(MoveOrderTest, checkBestMove) {
    MoveList moves = {};
    moves.add({false, 5, 0, Piece::None, 50});
    moves.add({true, 5, 0, Piece::None, 0});
    moves.add({false, 8, 34, Piece::None, 30});
    moves.add({false, 5, 0, Piece::None, 0});
    moves.add({false, 55, 40, Piece::Queen, 100000});

    int answers[5] = {100000, 50, 30, 0, 0};

    for (int i = 0; i < moves.count; i++) {
        moves.sortNext(i);

        EXPECT_EQ(moves.moves[i].orderScore, answers[i]);
    }
}
