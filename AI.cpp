#include "AI.h"
#include <cstdlib>

AI::AI(char mark) {
    computer = mark;
    visited = 0;
}

int AI::randomMove(const Board& board) {
    std::vector<int> empty = board.legalMoves();
    if (empty.empty()) return 0;

    int index = std::rand() % empty.size();
    return empty[index];
}

int AI::minimax(Board& board) {
    visited++;

    Result result = board.result();
    if (result == Result::Draw) return 0;
    if (result == Result::XWin) {
        if (computer == 'X') return 1;
        return -1;
    }
    if (result == Result::OWin) {
        if (computer == 'O') return 1;
        return -1;
    }

    bool myTurn = board.turn() == computer;
    int best;
    if (myTurn) best = -2;
    else best = 2;

    for (int pos = 1; pos <= 9; pos++) {
        if (!board.place(pos)) continue;
        int score = minimax(board);
        board.undo();

        if (myTurn && score > best) best = score;
        if (!myTurn && score < best) best = score;
    }
    return best;
}

int AI::evaluate(Board& board) {
    visited = 0;
    return minimax(board);
}

int AI::bestMove(Board& board) {
    visited = 1;
    if (board.turn() != computer) return 0;

    int bestPos = 0;
    int bestScore = -2;
    for (int pos = 1; pos <= 9; pos++) {
        if (!board.place(pos)) continue;

        bool ended = board.result() != Result::Playing;
        int score = minimax(board);
        board.undo();

        if (ended && score == 1) return pos;
        if (score > bestScore) {
            bestScore = score;
            bestPos = pos;
        }
    }
    return bestPos;
}

int AI::nodes() const {
    return visited;
}
