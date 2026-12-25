#include "Menu.h"
#include <iostream>
#include <sstream>

using namespace std;

namespace studio {
void title(const string& name) {
    cout << "\n----------------------------------------\n";
    cout << "  " << name << '\n';
    cout << "----------------------------------------\n";
}

string readLine(const string& prompt) {
    cout << prompt;
    string line;
    if (!getline(cin, line)) return "";

    size_t begin = line.find_first_not_of(" \t\r");
    if (begin == string::npos) return "";
    size_t end = line.find_last_not_of(" \t\r");
    return line.substr(begin, end - begin + 1);
}

int readNumber(const string& prompt, int low, int high) {
    while (cin) {
        string line = readLine(prompt);
        if (!cin) break;
        istringstream input(line);
        int value;
        char extra;
        if (input >> value && !(input >> extra)) {
            if (value >= low && value <= high) return value;
        }
        cout << "请输入 " << low << " 到 " << high << " 之间的一个整数。\n";
    }
    return -1;
}

bool confirm(const string& prompt) {
    cout << prompt << '\n';
    int answer = readNumber("1 确定，0 取消 > ", 0, 1);
    return answer == 1;
}

void showSteps(const string& steps) {
    cout << "落子顺序  ";
    if (steps.empty()) cout << "暂无";
    for (size_t i = 0; i < steps.size(); i++) {
        if (i != 0) cout << " → ";
        if (i % 2 == 0) cout << 'X';
        else cout << 'O';
        cout << steps[i];
    }
    cout << '\n';
}

void help() {
    title("操作说明");
    Board example;
    example.print();
    cout << "X 先走，O 后走。横、竖或对角线先连成三个就赢。\n";
    cout << "棋盘上的数字是空位编号。输入数字后按回车落子。\n";
    cout << "按 H 看推荐位置，按 A 比较所有空位的得分。\n";
    cout << "按 U 悔棋，按 R 重做。人机模式一次撤回一轮。\n";
    cout << "按 P 暂停，按 S 保存并返回，按 Q 认输。\n";
    cout << "按 N 重开本局。认输和重开都需要确认。\n";
    cout << "使用限时时，程序在每次按回车时检查超时。\n";
    cout << "每位玩家有一个续玩位置，完成的对局会进入历史记录。\n";
    cout << "复习 Minimax 可以先选主菜单 8，再选“一步获胜”。\n";
    readLine("按回车返回主菜单。");
}
}
