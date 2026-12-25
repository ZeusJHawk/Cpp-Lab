#include "Menu.h"
#include "../AI.h"
#include <iostream>

using namespace std;

namespace studio {
static string describe(int score) {
    if (score > 0) return "+1  能赢";
    if (score == 0) return " 0  能和";
    return "-1  会输";
}

void showAdvice(const Board& board, bool allScores) {
    if (board.result() != Result::Playing) {
        cout << "这局已经结束。\n";
        return;
    }

    Advice hint = analyze(board);
    cout << "建议 " << board.turn() << " 下在 " << hint.best << " 号位。\n";
    cout << hint.reason << '\n';
    if (!allScores) return;

    cout << "假设双方都下得最好，从 " << board.turn() << " 的角度评分。\n";
    for (int pos = 1; pos <= 9; pos++) {
        if (!board.isLegal(pos)) continue;
        cout << "  " << pos << " 号位    " << describe(hint.score[pos]);
        if (pos == hint.best) cout << "    推荐";
        cout << '\n';
    }
    cout << "各空位合计搜索 " << hint.nodes << " 个局面（含重复）。\n";
}

static void printEditor(const Grid& cells) {
    cout << '\n';
    for (int p = 1; p <= 9; p++) {
        cout << "  ";
        if (cells[p] == 0) cout << p;
        else cout << cells[p];
        if (p % 3 == 0) cout << '\n';
        else cout << "  |";
        if (p == 3 || p == 6) cout << "-----+-----+-----\n";
    }
    cout << '\n';
}

static bool setLayout(Grid& cells) {
    string input = readLine("从左到右逐行输入 9 格，用点表示空位，例如 XX..O.... > ");
    if (input.size() != 9) {
        cout << "总共需要 9 个字符。\n";
        return false;
    }

    Grid next{};
    for (int p = 1; p <= 9; p++) {
        char c = input[p - 1];
        if (c == '.') continue;
        if (c == 'x') c = 'X';
        if (c == 'o') c = 'O';
        if (c != 'X' && c != 'O') {
            cout << "只能输入 X、O 和英文句点。保留原有棋盘。\n";
            return false;
        }
        next[p] = c;
    }
    cells = next;
    return true;
}

static void changeCell(Grid& cells) {
    int pos = readNumber("格子编号，0 取消 > ", 0, 9);
    if (pos <= 0) return;
    int choice = readNumber("1 放 X，2 放 O，0 擦除 > ", 0, 2);
    if (choice == 1) cells[pos] = 'X';
    if (choice == 2) cells[pos] = 'O';
    if (choice == 0) cells[pos] = 0;
}

void customMenu(Library& db) {
    Grid cells{};
    while (cin) {
        title("自定义棋盘");
        printEditor(cells);
        string error;
        string steps = compose(cells, error);
        if (error.empty()) cout << "轮到 " << position(steps).turn() << " 下棋。\n";
        else cout << error << '\n';

        cout << "1 修改一格    2 输入整个棋盘    3 清空\n";
        cout << "4 一步获胜    5 必须防守        6 查看评分\n";
        cout << "7 人机接着下  8 双人接着下      9 保存题目\n";
        cout << "10 我的练习本                   0 返回\n";
        int choice = readNumber("请选择 > ", 0, 10);
        if (choice <= 0) return;
        if (choice == 1) changeCell(cells);
        if (choice == 2) setLayout(cells);
        if (choice == 3) cells = {};
        if (choice == 4) cells = gridOf(position("1425"));
        if (choice == 5) cells = gridOf(position("152"));
        if (choice < 6) continue;
        if (choice == 10) {
            exerciseMenu(db);
            continue;
        }

        if (!error.empty()) {
            cout << "请先修正棋盘再继续。\n";
            continue;
        }
        if (choice == 6) showAdvice(position(steps), true);
        if (choice == 9) saveExercise(db.active, steps);
        if (choice == 7 || choice == 8) {
            newGame(db, choice == 8, steps);
            return;
        }
    }
}

static void tryMove(Board board) {
    board.print();
    cout << "轮到 " << board.turn() << "，你会下在哪里？\n";
    int pos = readNumber("输入位置，0 返回 > ", 0, 9);
    if (pos <= 0) return;
    if (!board.isLegal(pos)) {
        cout << "这个位置已有棋子。\n";
        return;
    }

    Advice hint = analyze(board);
    cout << "你的走法得分  " << describe(hint.score[pos]) << '\n';
    if (hint.score[pos] == hint.score[hint.best]) {
        cout << "这一步达到了当前局面的最高分。\n";
    } else {
        cout << "另一个空位可以争取更好的结果。\n";
    }
    showAdvice(board, true);

    if (!confirm("查看走完这一步后，对方会怎样应对吗？")) return;
    board.place(pos);
    board.print();
    if (board.result() == Result::Playing) {
        int reply = computerMove(board, 4);
        cout << "对方选择 " << reply << " 号位。\n";
        board.place(reply);
        board.print();
    }
    char result = winner(board);
    if (result == 'D') cout << "和棋。\n";
    else if (result != '-') cout << result << " 获胜。\n";
}

static void compareChoices(Board board) {
    board.print();
    Advice hint = analyze(board);
    cout << "相同棋盘上，四种难度各走一次。\n";
    for (int level = 1; level <= 4; level++) {
        int pos = computerMove(board, level);
        cout << levelName(level) << "  选择 " << pos << " 号位";
        cout << "，预计结果  " << describe(hint.score[pos]) << '\n';
    }
    cout << "简单模式包含随机选择，重复运行时可能不同。\n";
}

static void explainSearch() {
    Board board = position("12354");
    char me = board.turn();
    AI solver(me);
    board.print();
    cout << "现在轮到 " << me << "，所有分数都从 " << me << " 的角度计算。\n";
    cout << "我方想取最大分，对方会尽量压低这个分数。\n";
    for (int first : board.legalMoves()) {
        board.place(first);
        cout << "\n假如我方先下 " << first << " 号位\n";
        if (board.result() == Result::Playing) {
            for (int second : board.legalMoves()) {
                board.place(second);
                int score = solver.evaluate(board);
                board.undo();
                cout << "  对方下 " << second << " 号位，后续最优得分为 " << score << '\n';
            }
        }
        cout << "这一步最终取分为 " << solver.evaluate(board) << '\n';
        board.undo();
    }
    cout << "\n比较所有走法后，我方选择 " << solver.bestMove(board) << " 号位。\n";
}

void studyMenu() {
    while (cin) {
        title("落子练习");
        cout << "这里的练习不会保存到正式战绩。\n";
        cout << "1 一步获胜    2 必须防守    3 最后一格\n";
        cout << "4 比较难度    5 分步讲解 Minimax    0 返回\n";
        int choice = readNumber("请选择 > ", 0, 5);
        if (choice <= 0) return;
        if (choice == 1) tryMove(position("1425"));
        if (choice == 2) tryMove(position("152"));
        if (choice == 3) tryMove(position("12536478"));
        if (choice == 4) compareChoices(position("159"));
        if (choice == 5) explainSearch();
    }
}
}
