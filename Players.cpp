#include "Menu.h"
#include <iostream>
#include <iomanip>

using namespace std;

namespace studio {
static void listPlayers(const Library& db) {
    for (const Profile& player : db.profiles) {
        if (player.id == db.active) cout << "* ";
        else cout << "  ";
        cout << player.id << ". " << player.nickname;

        int games = 0;
        for (const Game& game : db.games) {
            if (game.owner == player.id) games++;
        }
        cout << "   已完成 " << games << " 局";
        for (const Game& saved : db.drafts) {
            if (saved.owner == player.id) cout << "   有可继续的对局";
        }
        cout << '\n';
    }
}

static void changeName(Library& db, bool create) {
    int id = db.active;
    if (create) id = 0;
    string name = readLine("输入玩家昵称，回车取消 > ");
    if (name.empty()) return;
    if (name.size() > 64) {
        cout << "昵称过长，请控制在 64 字节内。\n";
        return;
    }

    if (db.changeProfile(id, name)) {
        cout << "当前玩家为 " << db.current().nickname << '\n';
    } else if (!db.warning.empty()) {
        cout << db.warning << '\n';
    } else {
        cout << "昵称已存在，请换一个昵称。\n";
    }
}

void playerMenu(Library& db) {
    while (cin) {
        title("玩家档案");
        cout << "星号表示正在使用的档案。\n";
        listPlayers(db);
        cout << "\n1 新建并切换   2 切换玩家   3 改昵称   0 返回\n";
        int choice = readNumber("请选择 > ", 0, 3);
        if (choice <= 0) return;
        if (choice == 1) changeName(db, true);
        if (choice == 2) {
            int id = readNumber("玩家编号，0 取消 > ", 0, 999999);
            if (id <= 0) continue;
            if (!db.switchProfile(id)) cout << "编号不存在或无法写入存档。\n";
            else cout << "已切换玩家。\n";
        }
        if (choice == 3) changeName(db, false);
    }
}

static void printSummary(const Stats& stats) {
    int total = stats.total();
    cout << "人机对战 " << total << " 局\n";
    cout << "胜 " << stats.wins << "  负 " << stats.losses;
    cout << "  和 " << stats.draws << '\n';
    if (total > 0) {
        cout << "胜率 " << formatPercent(stats.wins, total) << '\n';
        cout << "平均用时 " << timeText(stats.seconds / total) << '\n';
        cout << "最长连胜 " << stats.longest << " 局\n";
        cout << "使用提示或悔棋 " << stats.helped << " 局\n";
        cout << "共查看提示 " << stats.hints << " 次\n";
    }
    cout << "双人对战 " << stats.local << " 局，摆棋练习 " << stats.custom << " 局。\n";
}

static void difficultyReport(const Stats& stats) {
    title("各难度胜率");
    for (int i = 1; i <= 4; i++) {
        cout << levelName(i) << "  ";
        if (stats.byLevel[i] == 0) {
            cout << "尚未对战\n";
            continue;
        }
        cout << stats.wonLevel[i] << " 胜 / " << stats.byLevel[i] << " 局";
        cout << "  胜率 " << formatPercent(stats.wonLevel[i], stats.byLevel[i]) << '\n';
    }
}

static void openingReport(const Stats& stats) {
    title("先后手与首步分布");
    for (int i = 0; i < 2; i++) {
        if (i == 0) cout << "先手 X  ";
        else cout << "后手 O  ";
        cout << stats.side[i] << " 局";
        if (stats.side[i] > 0) {
            cout << "  胜率 " << formatPercent(stats.wonSide[i], stats.side[i]);
        }
        cout << '\n';
    }

    cout << "\n每个数字表示玩家第一步选择该格的次数。\n";
    for (int p = 1; p <= 9; p++) {
        cout << setw(5) << stats.opening[p];
        if (p % 3 == 0) cout << '\n';
        else cout << "  |";
        if (p == 3 || p == 6) cout << "-------+-------+-------\n";
    }
    int corner = stats.opening[1] + stats.opening[3] + stats.opening[7] + stats.opening[9];
    int edge = stats.opening[2] + stats.opening[4] + stats.opening[6] + stats.opening[8];
    cout << "中心 " << stats.opening[5] << " 次，角落 " << corner << " 次，边格 " << edge << " 次。\n";
}

static void recentReport(const Library& db) {
    title("最近十局人机对战");
    Filter filter;
    vector<int> ids = db.search(filter);
    Stats recent;
    for (int id : ids) {
        if (recent.total() == 10) break;
        const Game* match = nullptr;
        for (const Game& g : db.games) {
            if (g.id == id) {
                match = &g;
                break;
            }
        }
        if (match == nullptr || match->custom() || match->local()) continue;
        recent.add(*match);
        cout << "#" << id << "  " << match->date << "  ";
        cout << levelName(match->options.level) << "  " << match->outcome() << '\n';
    }
    cout << "最近 " << recent.total() << " 局的胜率为 ";
    cout << formatPercent(recent.wins, recent.total()) << '\n';
}

void statistics(Library& db) {
    Stats stats = db.stats();
    title(db.current().nickname + " 的战绩");
    printSummary(stats);
    cout << "人机胜率包括提示局，双人和摆棋单独统计。\n";
    if (stats.total() == 0) {
        cout << "完成一局人机对战后即可查看详细统计。\n";
        return;
    }

    while (cin) {
        cout << "\n1 分难度   2 先后手与开局   3 最近十局   0 返回\n";
        int option = readNumber("请选择 > ", 0, 3);
        if (option <= 0) return;
        if (option == 1) difficultyReport(stats);
        if (option == 2) openingReport(stats);
        if (option == 3) recentReport(db);
    }
}
}
