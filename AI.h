#pragma once
#include "Board.h"

class AI {
public:
    AI(char mark);
    static int randomMove(const Board& board);
    int bestMove(Board& board);
    int evaluate(Board& board);
    int nodes() const;

private:
    char computer;
    int visited;
    int minimax(Board& board);
};
