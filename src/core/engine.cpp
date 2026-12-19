#include "engine.h"

#include <limits.h>

#include <chrono>
#include <cmath>
#include <cstdlib>

#include "Types.h"
#include "board.h"
#include "log.h"

Move Engine::search() {
    startTime = std::chrono::steady_clock::now();

    nodesVisited = 0;
    searchAge++;

    int maxDepth = (game.info.depth == -1) ? 40 : game.info.depth;

    int alpha = -999999999, beta = 999999999;

    Move bestRootMove = {};
    bestRootMove.nullMove = true;

    for (int currentDepth = 1; (currentDepth <= maxDepth) && !shouldAbortSearch(); currentDepth++) {
        int eval = -negamax(currentDepth, alpha, beta, game.ply + 1);

        TTEntry entry;
        if (tt.probe(game.board.state.zhash, entry)) {
            bestRootMove = unpackMove(entry.bestMove);
            int absoluteEval = game.board.state.whiteToMove ? entry.eval : -entry.eval;
            logUci(currentDepth, absoluteEval, nodesVisited, bestRootMove, startTime);
        }

        if (std::abs(eval) > MATESCORE - 1000)
            break;
    }

    return bestRootMove;
}
int Engine::negamax(int maxDepth, int alpha, int beta, int ply) {
    nodesVisited++;

    TTEntry stored;
    bool foundInTT = tt.probe(game.board.state.zhash, stored);
    if (foundInTT) {
        if (stored.eval >= MATESCORE - 1000) {
            stored.eval -= ply;
        } else if (stored.eval <= -MATESCORE + 1000) {
            stored.eval += ply;
        }
        if (stored.depth >= maxDepth) {
            if (stored.type == NodeType::Exact)
                return stored.eval;
            if (stored.type == NodeType::Lowerbound && stored.eval >= beta)
                return stored.eval;
            if (stored.type == NodeType::Upperbound && stored.eval <= alpha)
                return stored.eval;
        }
    }

    if ((nodesVisited & 2048) == 0 && shouldAbortSearch())
        return 0;  // Discard value later

    if (maxDepth == 0)
        return quiescence(alpha, beta, ply);

    Colour activeColour = (Colour)game.board.state.whiteToMove;
    int bestScore = -999999;
    int alphaOrig = alpha;
    Move bestMoveThisNode = {};
    NodeType type = NodeType::Exact;

    MoveList moves = game.moveGenerator.getAllMoves();

    // If the stored best move is not null
    if (foundInTT && stored.bestMove != 0 && !((stored.bestMove >> 15) & 1)) {
        moves.setBestMove(unpackMove(stored.bestMove));
    }

    if (moves.count == 0) {
        bool inCheck =
            game.attackHandler.isSquareAttacked(game.board.getKingLocation(activeColour), invertColour(activeColour));
        return inCheck ? (-MATESCORE + ply) : 0;
    }

    // Check for special draws
    if (game.isDraw())
        return 0;

    for (int i = 0; i < moves.count; i++) {
        moves.sortNext(i);
        Move move = moves.moves[i];

        game.board.makeMove(move);

        int eval = -negamax(maxDepth - 1, -beta, -alpha, ply + 1);

        game.board.unmakeMove(move);

        if (eval > bestScore) {
            bestScore = eval;
            bestMoveThisNode = move;
        }

        if (eval >= beta) {
            type = NodeType::Lowerbound;
            break;
        }

        if (eval > alpha) {
            alpha = eval;
        }
    }
    int scoreToStore = bestScore;
    if (scoreToStore > MATESCORE - 1000)
        scoreToStore += ply;
    if (scoreToStore < -MATESCORE + 1000)
        scoreToStore -= ply;

    // Update TT with searched results
    if (bestScore <= alphaOrig)
        type = NodeType::Upperbound;

    tt.write(game.board.state.zhash, maxDepth, searchAge, scoreToStore, bestMoveThisNode, type);

    return bestScore;
}

int Engine::quiescence(int alpha, int beta, int ply) {
    nodesVisited++;

    if ((nodesVisited & 2047) == 0 && shouldAbortSearch())
        return 0;

    Colour activeColour = (Colour)game.board.state.whiteToMove;
    bool inCheck =
        game.attackHandler.isSquareAttacked(game.board.getKingLocation(activeColour), invertColour(activeColour));

    if (!inCheck) {
        int standPat = game.board.state.whiteToMove ? game.board.eval : -game.board.eval;

        if (standPat >= beta)
            return beta;
        if (standPat > alpha)
            alpha = standPat;
    }

    MoveList moves;
    if (inCheck) {
        moves = game.moveGenerator.getAllMoves();
    } else {
        moves = game.moveGenerator.getAllCaptures();
    }

    if (moves.count == 0) {
        if (inCheck)
            return -MATESCORE + ply;
        return 0;
    }

    for (int i = 0; i < moves.count; i++) {
        moves.sortNext(i);
        Move move = moves.moves[i];

        game.board.makeMove(move);
        int eval = -quiescence(-beta, -alpha, ply + 1);
        game.board.unmakeMove(move);

        if (eval >= beta)
            return beta;
        if (eval > alpha)
            alpha = eval;
    }

    return alpha;
}

void Engine::writeBestMove() {
    log(LogType::UCI_LOG, "info string Chesssir is calculating...");

    Move bestMove = search();
    std::string moveStr = convertMoveToAlgebraicNotation(bestMove);

    if (!moveStr.empty()) {
        log(LogType::UCI_LOG, "bestmove " + moveStr);
    }
}

bool Engine::shouldAbortSearch() {
    if (stopRequested)
        return true;

    auto now = std::chrono::steady_clock::now();
    auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - startTime);

    return ((elapsed >= timePerMove) && game.info.depth == -1);
}

std::chrono::seconds Engine::getTimePerMove() const {
    std::optional<std::chrono::seconds> myTime = game.board.enginePlaysWhite ? game.info.wtime : game.info.btime;
    int myInc = game.board.enginePlaysWhite ? game.info.winc : game.info.binc;

    if (game.info.timeToMove.has_value()) {
        return game.info.timeToMove.value();
    } else if (myTime.has_value()) {
        if (game.info.movesToGo != -1) {
            // Tournament mode
            return myTime.value() / game.info.movesToGo;
        } else {
            // Standard mode
            return (myTime.value() / 20) + std::chrono::seconds{myInc / 2};
        }
    } else {
        // Fallback default
        return std::chrono::seconds{5};
    }
}
