#include "Menu.h"
#include <fstream>
#include <sstream>
#include <iostream>

using namespace std;

namespace studio {

static string comment(int actual, int best) {
    if (actual == best) return "达到最佳得分";
    if (best == 1 && actual == 0) return "本可获胜，现在只能保和";
    if (best == 0 && actual == -1) return "本可保和，现在对方能赢";
    if (best == 1 && actual == -1) return "错过胜机，对方反而能赢";
    return "可以改进";
}

static void reviewStep(const Game& game, int index) {
    string prefix = game.steps.substr(0, index);
    Board before = position(prefix);
    int actual = game.steps[index] - '0';
    char player = before.turn();
    title("第 " + to_string(index + 1) + " 步之前");
    before.print();

    cout << "这一手轮到 " << player << "。原局选择了 " << actual << " 号位。\n";
    cout << "先想一想，如果重来一次你会选哪个位置？\n";
    int guess = readNumber("输入 1 到 9 试下，0 直接看讲解 > ", 0, 9);
    if (guess < 0) return;

    Advice hint = analyze(before);
    int bestScore = hint.score[hint.best];
    if (guess > 0) {
        if (!before.isLegal(guess)) {
            cout << "所选格子已经有棋子。\n";
        } else {
            int score = hint.score[guess];
            cout << "试下 " << guess << " 号位得 " << score << " 分。\n";
            cout << comment(score, bestScore) << "。\n";
        }
    }

    cout << "实战得分 " << hint.score[actual] << "，最高分 " << bestScore << "。\n";
    cout << "实战评价  " << comment(hint.score[actual], bestScore) << '\n';
    cout << "推荐位置  " << hint.best << "。 " << hint.reason << '\n';

    before.place(actual);
    cout << "\n原局落子后\n";
    before.print();
    if (actual != hint.best) {
        before.undo();
        before.place(hint.best);
        cout << "改用推荐走法后\n";
        before.print();
    }
}

void reviewGame(const Game& game) {
    int start = int(game.options.setup.size());
    int end = int(game.steps.size());
    if (start == end) {
        cout << "本局没有实际落子，无法复盘。\n";
        return;
    }
    title("逐步复盘");
    cout << "每一步都从当时落子的一方评分。1 为胜，0 为和，-1 为负。\n";
    cout << "假设双方接下来都走最好的棋，实际结果可能不同。\n";
    if (game.custom()) cout << "开局摆放的棋子不参与评分。\n";

    Board board = position(game.options.setup);
    int missedX = 0;
    int missedO = 0;
    for (int i = start; i < end; i++) {
        int actual = game.steps[i] - '0';
        char turn = board.turn();
        Advice hint = analyze(board);
        int score = hint.score[actual];
        int best = hint.score[hint.best];

        cout << "第 " << i + 1 << " 步  " << turn << " 下 " << actual;
        cout << "  得分 " << score << "  推荐 " << hint.best;
        cout << "  " << comment(score, best) << '\n';
        if (score < best) {
            if (turn == 'X') missedX++;
            else missedO++;
        }
        board.place(actual);
    }
    cout << "可改进步数  X 有 " << missedX << " 步，O 有 " << missedO << " 步。\n";
    if (game.ending != 0) cout << "这里只看落子质量，不给认输和超时评分。\n";

    while (cin) {
        int step = readNumber("选择步号查看棋盘，0 返回 > ", 0, end);
        if (step <= 0) return;
        if (step <= start) {
            cout << "该位置属于自定义起始局面。\n";
            continue;
        }
        reviewStep(game, step - 1);
    }
}

struct Exercise {
    string steps;
    string name;
};

static string exerciseFile(int player) {
    return "practice-" + to_string(player) + ".txt";
}

static vector<Exercise> loadExercises(int player) {
    vector<Exercise> result;
    ifstream file(exerciseFile(player));
    string line;
    while (getline(file, line)) {
        istringstream in(line);
        Exercise ex;
        in >> ex.steps;
        getline(in >> ws, ex.name);
        if (ex.name.empty() || ex.steps.empty()) continue;
        if (!validSteps(ex.steps)) continue;
        if (position(ex.steps).result() != Result::Playing) continue;
        result.push_back(ex);
    }
    return result;
}

void saveExercise(int player, const string& steps) {
    if (steps.empty()) {
        cout << "请先在棋盘上放几枚棋子。\n";
        return;
    }
    vector<Exercise> saved = loadExercises(player);
    for (const Exercise& ex : saved) {
        if (gridOf(position(ex.steps)) == gridOf(position(steps))) {
            cout << "已有相同局面，题名为 " << ex.name << "。\n";
            return;
        }
    }

    string name = readLine("给这道题起个名字，回车取消 > ");
    if (name.empty()) return;
    ofstream out(exerciseFile(player), ios::app);
    out << steps << ' ' << name << '\n';
    out.close();
    if (!out) cout << "无法写入练习文件。\n";
    else cout << "已保存到当前玩家的练习本。\n";
}

static bool solveExercise(const Exercise& ex) {
    title(ex.name);
    Board board = position(ex.steps);
    board.print();
    cout << "轮到 " << board.turn() << "，请选择一个最优位置。\n";
    int choice = readNumber("输入位置，0 放弃 > ", 0, 9);
    while (choice > 0 && !board.isLegal(choice)) {
        cout << "所选位置已有棋子。\n";
        choice = readNumber("再选一次，0 放弃 > ", 0, 9);
    }
    if (choice <= 0) return false;

    Advice hint = analyze(board);
    if (hint.score[choice] == hint.score[hint.best]) {
        cout << "答对了！这一步达到最佳分数。\n";
        return true;
    }
    cout << "这步有更好的选择。\n";
    showAdvice(board, true);
    return false;
}

void exerciseMenu(Library& db) {
    vector<Exercise> saved = loadExercises(db.active);
    if (saved.empty()) {
        cout << "练习本为空。请先在自定义棋盘中选择保存题目。\n";
        return;
    }

    while (cin) {
        title("我的练习本");
        int count = int(saved.size());
        for (int i = 0; i < count; i++) {
            cout << i + 1 << ". " << saved[i].name << '\n';
        }
        cout << "1 做一道题   2 按顺序练习全部   3 从题目开始对战   0 返回\n";
        int action = readNumber("请选择 > ", 0, 3);
        if (action <= 0) return;
        if (action == 2) {
            int correct = 0;
            for (const Exercise& ex : saved) {
                if (solveExercise(ex)) correct++;
                if (!cin) return;
            }
            cout << "共 " << count << " 题，答对 " << correct << " 题。";
            cout << "正确率 " << formatPercent(correct, count) << '\n';
        } else {
            int number = readNumber("选择题号，0 取消 > ", 0, count);
            if (number <= 0) continue;
            const Exercise& ex = saved[number - 1];
            if (action == 1) solveExercise(ex);
            if (action == 3) {
                position(ex.steps).print();
                newGame(db, false, ex.steps);
                return;
            }
        }
    }
}
}
