#include "Studio.h"
#include "../AI.h"
#include <algorithm>
#include <cmath>
#include <ctime>
#include <iomanip>
#include <sstream>

namespace studio {
using std::to_string;

Grid gridOf(const Board& board) {
    Grid grid{};
    char player = 'X';
    for (int p : board.moves()) {
        grid[p] = player;
        player = other(player);
    }
    return grid;
}

Line winningLine(const Grid& grid, char mark) {
    for (auto line : lines) {
        if (grid[line[0]] == mark && grid[line[1]] == mark && grid[line[2]] == mark)
            return line;
    }
    return {};
}

char other(char mark) {
    return mark == 'X' ? 'O' : 'X';
}

char winner(const Board& board) {
    switch (board.result()) {
        case Result::XWin: return 'X';
        case Result::OWin: return 'O';
        case Result::Draw: return 'D';
        default: return '-';
    }
}

bool validSteps(const string& steps) {
    if (steps.size() > 9) return false;
    Board board;
    for (char c : steps) {
        if (!board.place(c - '0')) return false;
    }
    return true;
}

Board position(const string& steps) {
    Board board;
    for (char c : steps) {
        if (!board.place(c - '0')) break;
    }
    return board;
}

string compose(const Grid& cells, string& error) {
    string x, o;
    error.clear();
    for (int p = 1; p <= 9; ++p) {
        if (cells[p] == 'X') x += char('0' + p);
        if (cells[p] == 'O') o += char('0' + p);
    }
    if (x.size() < o.size() || x.size() > o.size() + 1)
        error = "X 应与 O 一样多，或多一枚。";
    else if (winningLine(cells, 'X')[0] || winningLine(cells, 'O')[0])
        error = "已有三子连线，请移除一枚棋子。";
    else if (x.size() + o.size() == 9)
        error = "棋盘已满，请至少留一个空位。";
    if (!error.empty()) return {};
    string seed;
    for (size_t i = 0; i < x.size(); ++i) {
        seed += x[i];
        if (i < o.size()) seed += o[i];
    }
    return seed;
}

string timeText(int seconds) {
    std::ostringstream out;
    out << std::setfill('0') << std::setw(2) << seconds / 60
        << ':' << std::setw(2) << seconds % 60;
    return out.str();
}

string stamp() {
    auto now = std::time(nullptr);
    char buf[32]{};
    std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", std::localtime(&now));
    return buf;
}

string levelName(int level) {
    static const string names[] = {"双人", "简单", "普通", "困难", "大师"};
    return level >= 0 && level <= 4 ? names[level] : "全部";
}

string formatPercent(int part, int total) {
    if (total == 0) return "—";
    return to_string(int(std::round(part * 100.0 / total))) + "%";
}

static int complete(const Grid& grid, char mark) {
    for (auto line : lines) {
        int count = 0, empty = 0;
        for (int p : line) {
            if (grid[p] == mark) ++count;
            if (!grid[p]) empty = p;
        }
        if (count == 2 && empty) return empty;
    }
    return 0;
}

static string explain(const Grid& grid, char mark, int pos, int score) {
    Grid next = grid;
    next[pos] = mark;
    if (winningLine(next, mark)[0]) return "本手即可连成三子。";
    if (score < 0) return "局面已落后，最优应对下仍会输。";
    next[pos] = other(mark);
    if (winningLine(next, other(mark))[0]) return "封住对方下一手的连线。";
    if (score == 1) return "可形成连续威胁，争取强制获胜。";
    if (pos == 5) return "中央连接四条线，最优应对可保和。";
    if (pos % 2 == 1) return "占据角位，双方最优时可保和。";
    return "守住这一线，双方最优时可保和。";
}

Advice analyze(Board board) {
    Advice hint;
    char mark = board.turn();
    AI computer(mark);
    hint.best = computer.bestMove(board);
    if (hint.best == 0) return hint;

    for (int p = 1; p <= 9; p++) {
        if (!board.place(p)) continue;
        hint.score[p] = computer.evaluate(board);
        hint.nodes += computer.nodes();
        board.undo();
    }
    hint.reason = explain(gridOf(board), mark, hint.best, hint.score[hint.best]);
    return hint;
}

int computerMove(Board board, int level) {
    if (winner(board) != '-' || level == 0) return 0;
    if (level == 1) return AI::randomMove(board);

    char mark = board.turn();
    if (level == 4) {
        AI computer(mark);
        return computer.bestMove(board);
    }

    Grid grid = gridOf(board);
    int win = complete(grid, mark);
    if (win != 0) return win;

    int block = complete(grid, other(mark));
    if (block != 0) return block;

    if (level == 3) {
        if (board.isLegal(5)) return 5;
        int corners[] = {1, 3, 7, 9};
        for (int p : corners) {
            if (board.isLegal(p)) return p;
        }
    }
    return AI::randomMove(board);
}
}
