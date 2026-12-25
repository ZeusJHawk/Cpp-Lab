#include "../AI.h"

#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

void check(bool ok, const std::string& message) {
    if (!ok) {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(1);
    }
}

Board setup(const std::string& steps) {
    Board board;
    for (char digit : steps) check(board.place(digit - '0'), "bad test position");
    return board;
}

void testRules() {
    Board board;
    board.undo();
    check(!board.place(-1) && !board.place(0) && !board.place(10), "range");
    check(board.place(5) && !board.place(5) && board.turn() == 'O', "occupied");
    board.reset();
    check(board.moves().empty() && board.legalMoves().size() == 9, "reset");

    check(setup("14253").result() == Result::XWin, "row");
    check(setup("213476").result() == Result::Playing, "still playing");
    check(setup("213487").result() == Result::OWin, "column");
    check(setup("31527").result() == Result::XWin, "anti-diagonal");
    check(setup("125364789").result() == Result::XWin, "win on last step");
    board = setup("123546879");
    check(board.result() == Result::Draw && AI::randomMove(board) == 0, "full board");
    board = setup("14253");
    check(!board.place(6) && AI('O').bestMove(board) == 0, "game over");
    board.undo();
    check(AI('X').bestMove(board) == 3, "win now");
    board = setup("152");
    check(AI('O').bestMove(board) == 3, "block a win");
    board = setup("12354687");
    check(AI::randomMove(board) == 9, "only legal move");
    std::cout << "PASS  board rules, input range, random move, win and block\n";
}

void playAll(Board& board, AI& ai, char computer, int& wins, int& draws) {
    Result state = board.result();
    if (state == Result::Draw) {
        ++draws;
    } else if (state != Result::Playing) {
        check((state == Result::XWin) == (computer == 'X'), "computer lost");
        ++wins;
    } else if (board.turn() == computer) {
        check(board.place(ai.bestMove(board)), "AI move");
        playAll(board, ai, computer, wins, draws);
        board.undo();
    } else {
        for (int pos : board.legalMoves()) {
            board.place(pos);
            playAll(board, ai, computer, wins, draws);
            board.undo();
        }
    }
}

void testStudio();

int main() {
    testRules();
    testStudio();
    Board board;
    for (char computer : {'X', 'O'}) {
        int wins = 0, draws = 0;
        AI ai(computer);
        playAll(board, ai, computer, wins, draws);
        std::cout << "PASS  AI " << computer << ": " << wins << " wins, " << draws
                  << " draws, 0 losses\n";
    }
}
