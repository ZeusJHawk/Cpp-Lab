#include "Studio.h"
#include <algorithm>

namespace studio {

bool Game::seriesOver() const {
    return options.target == 1 || left >= options.target || right >= options.target;
}

string Game::outcome() const {
    if (!finished()) return "未完成";
    if (result == 'D') return "和棋";
    if (local()) return string(1, result) + " 获胜";
    return won() ? "获胜" : "落败";
}

string Game::mode() const {
    if (custom()) return local() ? "摆棋 · 双人" : "摆棋 · " + levelName(options.level);
    return local() ? "双人对战" : "人机 · " + levelName(options.level);
}

bool Game::valid() const {
    if (id < 0 || owner < 1 || !validSteps(steps)) return false;
    if (options.level < 0 || options.level > 4) return false;
    if (options.player != 'X' && options.player != 'O') return false;
    if (local() && options.player != 'X') return false;
    if (options.target < 1 || options.target > 3) return false;
    if (left < 0 || right < 0 || left > options.target || right > options.target) return false;
    if (options.limit != 0 && options.limit != 15 && options.limit != 30 && options.limit != 60)
        return false;
    if (elapsed < 0 || elapsed > 31536000 || remaining < 0 || remaining > options.limit)
        return false;
    if (hints < 0 || undos < 0 || ending < 0 || ending > 2) return false;
    if (steps.compare(0, options.setup.size(), options.setup) != 0) return false;
    if (winner(position(options.setup)) != '-') return false;
    if (note.size() > 400 || note.find_first_of("\r\n") != string::npos) return false;
    if (date.empty() || date.size() > 32) return false;
    Board board = position(steps);
    if (ending != 0) return winner(board) == '-' && result == other(board.turn());
    return winner(board) == result;
}

void Session::start(Options options, int owner, int left, int right) {
    Game initial;
    initial.owner = owner;
    initial.options = options;
    initial.steps = options.setup;
    initial.left = left;
    initial.right = right;
    initial.date = stamp();
    initial.remaining = options.limit;
    resume(initial);
}

void Session::resume(const Game& saved) {
    game = saved;
    board = position(saved.steps);
    future.clear();
}

bool Session::nextRound() {
    if (!game.finished()) return false;
    Options options = game.options;
    int left = game.left, right = game.right;
    if (game.seriesOver()) left = right = 0;
    if (!game.local() && !game.custom()) options.player = other(options.player);
    start(options, game.owner, left, right);
    return true;
}

bool Session::isComputer() const {
    return !game.finished() && !game.local() && board.turn() != game.options.player;
}

void Session::finish(char result, int cause) {
    game.result = result;
    game.ending = cause;
    game.date = stamp();
    if (result == game.options.player) ++game.left;
    if (result == other(game.options.player)) ++game.right;
    future.clear();
}

void Session::concede(int cause) {
    if (!game.finished() && !isComputer()) finish(other(board.turn()), cause);
}

bool Session::play(int pos) {
    if (game.finished() || !board.place(pos)) return false;
    game.steps += char('0' + pos);
    future.clear();
    game.remaining = game.options.limit;
    char result = winner(board);
    if (result != '-') finish(result, 0);
    return true;
}

bool Session::canUndo() const {
    if (game.finished() || isComputer()) return false;
    size_t n = game.local() ? 1 : 2;
    return game.steps.size() >= game.options.setup.size() + n;
}

bool Session::undo() {
    if (!canUndo()) return false;
    future.push_back(game.steps);
    int count = game.local() ? 1 : 2;
    for (int i = 0; i < count; ++i) {
        board.undo();
        game.steps.pop_back();
    }
    ++game.undos;
    game.remaining = game.options.limit;
    return true;
}

bool Session::redo() {
    if (!canRedo()) return false;
    game.steps = future.back();
    future.pop_back();
    board = position(game.steps);
    game.remaining = game.options.limit;
    return true;
}

void Session::passTime(int seconds) {
    if (game.finished() || isComputer() || seconds <= 0) return;
    if (game.options.limit == 0) {
        game.elapsed += seconds;
        return;
    }
    if (seconds >= game.remaining) {
        game.elapsed += game.remaining;
        game.remaining = 0;
        concede(2);
    } else {
        game.elapsed += seconds;
        game.remaining -= seconds;
    }
}

void Stats::add(const Game& game) {
    if (!game.finished()) return;
    if (game.custom()) {
        ++custom;
        return;
    }
    if (game.local()) {
        ++local;
        return;
    }
    seconds += game.elapsed;
    hints += game.hints;
    helped += game.assisted();
    int level = game.options.level;
    int sideIndex = 0;
    if (game.options.player == 'O') sideIndex = 1;
    ++byLevel[level];
    ++side[sideIndex];
    if (game.steps.size() > static_cast<size_t>(sideIndex))
        ++opening[game.steps[sideIndex] - '0'];
    if (game.won()) {
        ++wins;
        ++wonLevel[level];
        ++wonSide[sideIndex];
        streak++;
        if (streak > longest) longest = streak;
    } else {
        streak = 0;
        if (game.result == 'D') ++draws;
        else ++losses;
    }
}

bool Filter::accepts(const Game& game) const {
    if (starred && !game.favorite) return false;
    if (level >= 0 && level != game.options.level) return false;
    if (result == 1 && !game.won()) return false;
    if (result == 2 && game.result != 'D') return false;
    if (result == 3 && game.result != other(game.options.player)) return false;
    if (query.empty()) return true;
    return game.note.find(query) != string::npos ||
           game.date.find(query) != string::npos ||
           std::to_string(game.id) == query;
}
}
