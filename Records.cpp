#include "Menu.h"
#include <iostream>
#include <fstream>

using namespace std;

namespace studio {
static void showOne(const Game& game) {
    cout << "#" << game.id << "  " << game.date << "  " << game.mode();
    cout << "  " << game.outcome() << "  " << timeText(game.elapsed);
    if (game.favorite) cout << "  [收藏]";
    if (game.assisted()) cout << "  [辅助]";
    if (!game.note.empty()) cout << "  " << game.note;
    cout << '\n';
}

static void details(const Game& game) {
    showOne(game);
    if (!game.local()) cout << "玩家执 " << game.options.player << '\n';
    if (game.custom()) {
        cout << "起始棋盘\n";
        position(game.options.setup).print();
    }
    if (game.ending == 1) cout << "结束原因  认输\n";
    if (game.ending == 2) cout << "结束原因  超时\n";
    if (game.options.limit > 0) cout << "每步限时 " << game.options.limit << " 秒。\n";
    if (game.options.target > 1) {
        cout << "目标胜场 " << game.options.target;
        cout << "，当时比分 " << game.left << " : " << game.right << '\n';
    }
    cout << "悔棋 " << game.undos << " 次，提示 " << game.hints << " 次。\n";
    showSteps(game.steps);
}

void replay(const Game& game) {
    int first = int(game.options.setup.size());
    int end = int(game.steps.size());
    int step = first;
    bool all = false;
    title("棋谱回放");
    showOne(game);
    while (cin) {
        Board board = position(game.steps.substr(0, step));
        cout << "\n第 " << step - first << " / " << end - first << " 步";
        if (step == first) cout << "  起始局面";
        else cout << "  " << other(board.turn()) << " 下在 " << game.steps[step - 1] << " 号位";
        board.print();

        if (step == end) {
            cout << "回放结束，" << game.outcome() << "。\n";
            if (game.ending == 1) cout << "本局因认输结束。\n";
            if (game.ending == 2) cout << "本局因超时结束。\n";
            all = false;
        }
        if (all) {
            step++;
            continue;
        }

        cout << "回车下一步  B 上一步  A 走完  J 跳转  H 分析  0 返回\n";
        string cmd = readLine("回放 > ");
        if (cmd == "0" || !cin) return;
        if (cmd.empty()) {
            if (step == end) return;
            step++;
        } else if (cmd == "b" || cmd == "B") {
            if (step > first) step--;
            else cout << "已经是起点。\n";
        } else if (cmd == "a" || cmd == "A") {
            if (step < end) {
                step++;
                all = true;
            } else {
                step = first;
                all = true;
            }
        } else if (cmd == "j" || cmd == "J") {
            int target = readNumber("跳到第几步 > ", 0, end - first);
            if (target < 0) return;
            step = first + target;
        } else if (cmd == "h" || cmd == "H") {
            showAdvice(board, true);
        } else {
            cout << "没有这个回放指令。\n";
        }
    }
}

static void editNote(Library& db, Game& game) {
    cout << "原备注  " << game.note << '\n';
    string note = readLine("输入新备注，直接回车清空 > ");
    if (!cin) return;
    if (note.size() > 400) {
        cout << "备注太长，最多 400 字节。\n";
        return;
    }
    string old = game.note;
    game.note = note;
    if (db.commit()) cout << "已保存备注。\n";
    else {
        game.note = old;
        cout << db.warning << '\n';
    }
}

static void exportRecord(Library& db, int id) {
    string name = "game-" + to_string(id) + ".yizhi";
    if (ifstream(name).good()) {
        if (!confirm("同名棋谱已存在，是否覆盖？")) return;
    }
    if (db.exportGame(id, name)) {
        cout << "棋谱已保存到程序工作目录下的 " << name << '\n';
    } else {
        cout << "无法导出，请检查目录权限。\n";
    }
}

static void recordMenu(Library& db, int id) {
    Game* game = db.find(id);
    if (game == nullptr) {
        cout << "当前玩家没有这个编号的记录。\n";
        return;
    }

    while (cin) {
        title("对局详情");
        details(*game);
        cout << "\n1 回放   2 改备注   3 收藏或取消收藏\n";
        cout << "4 导出   5 删除     6 从某一步试下\n";
        cout << "7 逐步复盘与试答   0 返回\n";
        int option = readNumber("请选择 > ", 0, 7);
        if (option <= 0) return;
        if (option == 1) replay(*game);
        if (option == 7) reviewGame(*game);
        if (option == 2) editNote(db, *game);
        if (option == 3) {
            game->favorite = !game->favorite;
            if (!db.commit()) {
                game->favorite = !game->favorite;
                cout << db.warning << '\n';
            }
        }
        if (option == 4) exportRecord(db, id);
        if (option == 5 && confirm("确认永久删除这条棋谱？")) {
            if (db.removeGame(id)) cout << "已删除。\n";
            else cout << "删除失败。\n";
            return;
        }
        if (option == 6) {
            int start = int(game->options.setup.size());
            int end = int(game->steps.size());
            if (end <= start) {
                cout << "本局尚未落子就结束了。\n";
                continue;
            }
            int n = readNumber("从第几步之后重新下，0 为起点 > ", 0, end - start - 1);
            if (n < 0) return;
            string seed = game->steps.substr(0, start + n);
            position(seed).print();
            cout << "新对局会单独保存，原棋谱不变。\n";
            newGame(db, false, seed);
            return;
        }
    }
}

static void setFilter(Filter& filter) {
    cout << "0 不限    1 双人    2 简单    3 普通    4 困难    5 大师\n";
    int level = readNumber("指定模式 > ", 0, 5);
    if (level < 0) return;
    filter.level = level - 1;
    filter.result = readNumber("0 全部结果，1 胜，2 和，3 负（双人按 X）> ", 0, 3);
    filter.starred = readNumber("0 全部，1 只看收藏 > ", 0, 1) == 1;
    filter.query = readLine("搜索编号、日期或备注，回车跳过 > ");
}

void historyMenu(Library& db) {
    Filter filter;
    int page = 0;
    const int pageSize = 8;
    while (cin) {
        vector<int> ids = db.search(filter);
        int count = int(ids.size());
        if (page * pageSize >= count) page = 0;
        title("历史对局");
        if (ids.empty()) cout << "没有匹配的记录。\n";
        else {
            int begin = page * pageSize;
            for (int i = begin; i < count && i < begin + pageSize; i++) {
                showOne(*db.find(ids[i]));
            }
            int pages = (count + pageSize - 1) / pageSize;
            cout << "共 " << count << " 局，第 " << page + 1 << " / " << pages << " 页。\n";
        }

        cout << "\n1 查看某局   2 设置筛选   3 清除筛选   4 排序\n";
        cout << "5 上一页     6 下一页     0 返回主菜单\n";
        int action = readNumber("请选择 > ", 0, 6);
        if (action <= 0) return;
        if (action == 1) {
            int id = readNumber("输入对局编号，0 返回 > ", 0, 99999999);
            if (id > 0) recordMenu(db, id);
        }
        if (action == 2) {
            setFilter(filter);
            page = 0;
        }
        if (action == 3) {
            filter = Filter{};
            page = 0;
        }
        if (action == 4) {
            filter.sort = readNumber("0 最新在前，1 最早在前，2 用时最长在前 > ", 0, 2);
            page = 0;
        }
        if (action == 5 && page > 0) page--;
        if (action == 6 && (page + 1) * pageSize < count) page++;
    }
}

void fileMenu(Library& db) {
    while (cin) {
        title("棋谱导入导出");
        cout << "棋谱将导入玩家 " << db.current().nickname << " 的档案。\n";
        cout << "1 导出一局  2 导入 .yizhi 棋谱  3 导入旧版 games.txt\n";
        cout << "4 导入随附的 5 局示例   0 返回\n";
        int choice = readNumber("请选择 > ", 0, 4);
        if (choice <= 0) return;
        if (choice == 1) {
            int id = readNumber("棋谱编号 > ", 1, 99999999);
            if (db.find(id)) exportRecord(db, id);
            else cout << "找不到这个编号。\n";
            continue;
        }

        int count = 0;
        if (choice == 2) {
            string file = readLine("输入棋谱文件名或完整路径 > ");
            if (file.empty()) continue;
            count = db.importGames(file);
        }
        if (choice == 3) count = db.importClassic("games.txt");
        if (choice == 4) {
            if (!confirm("示例将计入当前玩家的统计，建议先创建练习档案。是否继续？")) continue;
            count = db.importClassic("tests/sample_games.txt");
        }
        if (count < 0) cout << "请检查文件名、格式及读写权限。\n";
        else if (count == 0) cout << "未发现新棋谱，重复或无效记录已跳过。\n";
        else cout << "成功导入 " << count << " 条记录。\n";
    }
}
}
