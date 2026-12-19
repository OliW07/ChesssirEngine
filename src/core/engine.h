#pragma once

#include <atomic>
#include <chrono>

#include "Types.h"
#include "transpositionTable.h"

class Game;

class Engine {
    private:
    Game& game;

    public:
    explicit Engine(Game& gameParam) : game(gameParam), timePerMove(getTimePerMove()) {}
    long long nodesVisited = 0;
    int searchAge = 0;
    std::chrono::seconds timePerMove;
    std::chrono::time_point<std::chrono::steady_clock> startTime;
    std::atomic<bool> stopRequested = false;
    TranspositionTable tt{512};

    Move search();
    void writeBestMove();
    bool shouldAbortSearch();
    int negamax(int maxDepth, int alpha, int beta, int ply);
    int quiescence(int alpha, int beta, int ply);
    std::chrono::seconds getTimePerMove() const;
};
