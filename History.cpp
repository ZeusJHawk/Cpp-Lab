#include "model/Studio.h"
#include <fstream>
#include <sstream>

namespace studio {

static bool readOldGame(const string& line, Game& game) {
    std::istringstream input(line);
    int oldId;
    string mark, mode, moves, result;
    if (!(input >> oldId >> mark >> mode >> moves >> result)) return false;
    if (oldId < 1 || (mark != "X" && mark != "O")) return false;

    if (mode == "random") game.options.level = 1;
    else if (mode == "minimax") game.options.level = 4;
    else if (mode == "local") game.options.level = 0;
    else return false;

    game.options.player = mark[0];
    game.date = "旧版 #" + std::to_string(oldId);
    if (moves.size() > 17 || moves.size() % 2 == 0) return false;

    for (size_t i = 0; i < moves.size(); i++) {
        if (i % 2 == 1) {
            if (moves[i] != ',') return false;
        } else {
            if (moves[i] < '1' || moves[i] > '9') return false;
            game.steps += moves[i];
        }
    }

    if (result == "XWin") game.result = 'X';
    else if (result == "OWin") game.result = 'O';
    else if (result == "Draw") game.result = 'D';
    else return false;

    std::getline(input >> std::ws, game.note);
    return game.valid();
}

int Library::importClassic(const string& source) {
    std::ifstream input(source);
    if (!input || locked) return -1;

    int count = 0;
    string line;
    while (std::getline(input, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.substr(0, 3) == "\xEF\xBB\xBF") line.erase(0, 3);

        Game game;
        game.owner = active;
        if (!readOldGame(line, game)) continue;

        bool repeat = false;
        for (const Game& old : games) {
            if (old.owner == active && old.date == game.date) {
                repeat = true;
                break;
            }
        }
        if (repeat) continue;
        game.id = nextId++;
        games.push_back(game);
        count++;
    }
    if (count > 0 && !commit()) return -1;
    return count;
}
}
