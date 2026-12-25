#pragma once

#include <vector>

enum class Result { Playing, XWin, OWin, Draw };

class Board {
public:
    Board();
    void reset();
    void print() const;
    char turn() const;
    bool isLegal(int pos) const;
    bool place(int pos);
    void undo();
    std::vector<int> legalMoves() const;
    Result result() const;
    const std::vector<int>& moves() const { return steps; }

private:
    char cells[3][3];
    std::vector<int> steps;
};
