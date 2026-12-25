#include "Board.h"

#include <iostream>

Board::Board() {
    reset();
}

void Board::reset() {
    for (auto& row : cells) {
        for (char& cell : row) cell = '.';
    }
    steps.clear();
}

void Board::print() const {
    std::cout << '\n';
    for (int row = 0; row < 3; ++row) {
        std::cout << "    ";
        for (int col = 0; col < 3; ++col) {
            char cell = cells[row][col];
            if (cell == '.') cell = static_cast<char>('1' + row * 3 + col);
            std::cout << ' ' << cell << ' ';
            if (col < 2) std::cout << '|';
        }
        std::cout << '\n';
        if (row < 2) std::cout << "    ---+---+---\n";
    }
    std::cout << '\n';
}

char Board::turn() const {
    return steps.size() % 2 == 0 ? 'X' : 'O';
}

bool Board::isLegal(int pos) const {
    if (pos < 1 || pos > 9) return false;
    return cells[(pos - 1) / 3][(pos - 1) % 3] == '.' && result() == Result::Playing;
}

bool Board::place(int pos) {
    if (!isLegal(pos)) return false;
    cells[(pos - 1) / 3][(pos - 1) % 3] = turn();
    steps.push_back(pos);
    return true;
}

void Board::undo() {
    if (steps.empty()) return;
    int pos = steps.back();
    cells[(pos - 1) / 3][(pos - 1) % 3] = '.';
    steps.pop_back();
}

std::vector<int> Board::legalMoves() const {
    std::vector<int> positions;
    if (result() == Result::Playing) {
        for (int pos = 1; pos <= 9; ++pos) {
            if (cells[(pos - 1) / 3][(pos - 1) % 3] == '.') positions.push_back(pos);
        }
    }
    return positions;
}

Result Board::result() const {
    for (char mark : {'X', 'O'}) {
        Result win = (mark == 'X') ? Result::XWin : Result::OWin;
        for (int i = 0; i < 3; ++i) {
            if (cells[i][0] == mark && cells[i][1] == mark && cells[i][2] == mark)
                return win;
            if (cells[0][i] == mark && cells[1][i] == mark && cells[2][i] == mark)
                return win;
        }
        if (cells[1][1] == mark &&
            ((cells[0][0] == mark && cells[2][2] == mark) ||
             (cells[0][2] == mark && cells[2][0] == mark))) {
            return win;
        }
    }
    return steps.size() == 9 ? Result::Draw : Result::Playing;
}
