#include "menu/Menu.h"
#include <cstdlib>
#include <ctime>
#include <iostream>

#ifdef _WIN32
#include <windows.h>
#endif

using namespace std;
using namespace studio;

void mainMenu(Library& db) {
    title("井字棋");
    cout << "当前玩家  " << db.current().nickname << '\n';
    if (db.draft() != nullptr) {
        cout << "有一局尚未结束，输入 3 可以接着下。\n";
    }

    cout << "\n  1. 人机对战        2. 双人对战\n";
    cout << "  3. 继续上次对局    4. 历史与回放\n";
    cout << "  5. 战绩统计        6. 玩家档案\n";
    cout << "  7. 自定义棋盘      8. 落子练习\n";
    cout << "  9. 棋谱导入导出   10. 操作说明\n";
    cout << "  0. 退出\n";
}

void run() {
    Library db;
    if (!db.load()) {
        cout << db.warning << '\n';
        cout << "请先备份并检查 players.dat，原文件不会被覆盖。\n";
        return;
    }

    while (cin) {
        mainMenu(db);
        int choice = readNumber("请选择 > ", 0, 10);
        if (choice <= 0) break;

        switch (choice) {
            case 1: newGame(db, false); break;
            case 2: newGame(db, true); break;
            case 3: resumeGame(db); break;
            case 4: historyMenu(db); break;
            case 5: statistics(db); break;
            case 6: playerMenu(db); break;
            case 7: customMenu(db); break;
            case 8: studyMenu(); break;
            case 9: fileMenu(db); break;
            case 10: help(); break;
        }
    }
    cout << "再见！\n";
}

int main() {
#ifdef _WIN32
    UINT input = GetConsoleCP();
    UINT output = GetConsoleOutputCP();
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
#endif

    srand(static_cast<unsigned int>(time(nullptr)));
    run();
    cout.flush();

#ifdef _WIN32
    SetConsoleCP(input);
    SetConsoleOutputCP(output);
#endif
    return 0;
}
