#include "Menu.h"
#include <iostream>
#include <ctime>

using namespace std;

namespace studio {

static bool chooseOptions(Options& options, bool local) {
    if (local) {
        options.level = 0;
        options.player = 'X';
        cout << "第一位玩家执 X，第二位玩家执 O。\n";
    } else {
        if (options.setup.empty()) {
            int side = readNumber("1 玩家先手，2 电脑先手，0 返回 > ", 0, 2);
            if (side <= 0) return false;
            if (side == 2) options.player = 'O';
        } else {
            char turn = position(options.setup).turn();
            cout << "摆好的局面轮到 " << turn << " 落子。\n";
            int side = readNumber("1 我接着下，2 电脑接着下，0 返回 > ", 0, 2);
            if (side <= 0) return false;
            if (side == 1) options.player = turn;
            else options.player = other(turn);
        }

        cout << "\n  1. 简单    随机选空位\n";
        cout << "  2. 普通    能赢先赢，否则堵住对方\n";
        cout << "  3. 困难    在攻防基础上优先选中心和角\n";
        cout << "  4. 大师    用 Minimax 搜索到终局\n";
        options.level = readNumber("选择难度，0 返回 > ", 0, 4);
        if (options.level <= 0) return false;
    }

    int mode = readNumber("1 直接开始（单局不限时），2 设置赛制和限时，0 返回 > ", 0, 2);
    if (mode <= 0) return false;
    if (mode == 1) return true;

    if (options.setup.empty()) {
        options.target = readNumber("1 单局，2 先胜两局，3 先胜三局，0 返回 > ", 0, 3);
        if (options.target <= 0) return false;
    }
    int timer = readNumber("每步限时  0 不限  1 十五秒  2 三十秒  3 六十秒 > ", 0, 3);
    if (timer < 0) return false;
    int limits[] = {0, 15, 30, 60};
    options.limit = limits[timer];
    return true;
}

static void showRound(const Session& session) {
    const Game& game = session.game;
    title(game.mode());
    if (!game.local()) {
        cout << "玩家执 " << game.options.player;
        cout << "，电脑执 " << other(game.options.player) << "。\n";
    }
    if (game.options.target > 1) {
        cout << "先赢 " << game.options.target << " 局。";
        if (game.local()) cout << "X 对 O";
        else cout << "玩家对电脑";
        cout << "  " << game.left << " : " << game.right << '\n';
    }
    if (game.custom()) {
        cout << "从指定局面开始，悔棋不会退到起点以前。\n";
    }
    cout << "1~9 落子    H 提示    A 评分    U 悔棋    R 重做\n";
    cout << "P 暂停      S 保存返回    N 重开    Q 认输\n";
    session.board.print();
}

static bool save(Library& db, Session& session) {
    if (db.remember(session.game)) return true;
    cout << "保存失败，请检查存档及写入权限。\n";
    if (!db.warning.empty()) cout << db.warning << '\n';
    return false;
}

static void showResult(const Game& game) {
    cout << "\n本局结果  " << game.outcome() << '\n';
    if (game.ending == 1) cout << other(game.result) << " 认输。\n";
    if (game.ending == 2) cout << other(game.result) << " 用时已到。\n";
    if (game.result != 'D') cout << "胜方为 " << game.result << "。\n";
    cout << "实际落子 " << game.steps.size() - game.options.setup.size() << " 步";
    cout << "，用时 " << timeText(game.elapsed) << '\n';
    cout << "使用提示 " << game.hints << " 次，悔棋 " << game.undos << " 次。\n";
    showSteps(game.steps);
    if (game.options.target > 1) {
        if (game.seriesOver()) cout << "系列赛结束";
        else cout << "当前比分";
        cout << "  " << game.left << " : " << game.right << '\n';
    }
}

static bool askNext(Session& session) {
    while (cin) {
        if (session.game.seriesOver()) cout << "\n1 再来一局";
        else cout << "\n1 继续系列赛";
        int choice = readNumber("，2 回放本局，0 回主菜单 > ", 0, 2);
        if (choice <= 0) return false;
        if (choice == 1) return session.nextRound();
        replay(session.game);
    }
    return false;
}

static void playComputer(Session& session) {
    char mark = session.board.turn();
    int pos = computerMove(session.board, session.game.options.level);
    session.play(pos);
    cout << "电脑 " << mark << " 下在 " << pos << " 号位。\n";
    session.board.print();
}

static void undoOrRedo(Session& session, bool undo) {
    if (undo) {
        if (!session.undo()) {
            cout << "现在没有可以撤回的完整回合。\n";
            return;
        }
        cout << "已经悔棋。\n";
    } else {
        if (!session.redo()) {
            cout << "没有可以重做的棋步。\n";
            return;
        }
        cout << "已恢复刚才撤销的走法。\n";
    }
    session.board.print();
}

static bool playerCommand(Session& session) {
    Game& game = session.game;
    cout << "轮到 " << session.board.turn() << " 落子";
    if (game.options.limit > 0) cout << "，剩余 " << game.remaining << " 秒";

    time_t start = time(nullptr);
    string input = readLine(" > ");
    if (!cin) return false;
    session.passTime(int(difftime(time(nullptr), start)));
    if (game.finished()) return true;

    if (input.size() != 1) {
        cout << "一次只能输入一个格子编号或一个指令。\n";
        return true;
    }

    char c = input[0];
    if (c >= '1' && c <= '9') {
        int pos = c - '0';
        if (session.play(pos)) session.board.print();
        else cout << "这个位置已经有棋子，请重新选择。\n";
        return true;
    }

    if (c >= 'a' && c <= 'z') c = c - 'a' + 'A';
    switch (c) {
        case 'H':
        case 'A':
            showAdvice(session.board, c == 'A');
            game.hints++;
            break;
        case 'U':
            undoOrRedo(session, true);
            break;
        case 'R':
            undoOrRedo(session, false);
            break;
        case 'P':
            readLine("已暂停，按回车继续。");
            session.board.print();
            break;
        case 'S':
            return false;
        case 'Q':
            if (confirm("确认认输？本局会计入结果。")) session.concede(1);
            break;
        case 'N':
            if (confirm("确认重开本局？保留系列赛比分。")) {
                session.start(game.options, game.owner, game.left, game.right);
                showRound(session);
            }
            break;
        default:
            cout << "无效输入。落子请输入 1 到 9，查看提示请输入 H。\n";
    }
    return true;
}

static void playRounds(Library& db, Session& session) {
    while (cin) {
        showRound(session);
        if (!save(db, session)) return;

        while (!session.game.finished()) {
            if (session.isComputer()) {
                playComputer(session);
            } else if (!playerCommand(session)) {
                if (save(db, session)) cout << "已保存，下次可从主菜单选择 3 继续。\n";
                return;
            }

            if (!save(db, session)) return;
        }
        showResult(session.game);
        cout << "已保存为第 " << session.game.id << " 局。\n";
        if (!askNext(session)) return;
    }
}

void newGame(Library& db, bool local, string setup) {
    if (local) title("双人对战");
    else title("人机对战");

    Options options;
    options.setup = setup;
    if (!chooseOptions(options, local)) return;
    if (db.draft() != nullptr) {
        if (!confirm("已有未完成对局，确定用新局覆盖它吗？")) return;
    }

    Session session;
    session.start(options, db.active);
    playRounds(db, session);
}

void resumeGame(Library& db) {
    const Game* saved = db.draft();
    if (saved == nullptr) {
        cout << "当前玩家没有未完成的对局。\n";
        return;
    }
    Session session;
    session.resume(*saved);
    cout << "恢复上次进度。\n";
    showSteps(session.game.steps);
    playRounds(db, session);
}
}
