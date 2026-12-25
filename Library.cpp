#include "Studio.h"
#include <algorithm>
#include <cerrno>
#include <cstdio>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif
#include <fstream>
#include <sstream>

namespace studio {
static string saveText(const string& text) {
    string result = "\"";
    for (char c : text) {
        if (c == '"' || c == '\\') result += '\\';
        result += c;
    }
    return result + '"';
}

static bool readText(std::istream& in, string& text) {
    in >> std::ws;
    if (in.peek() != '"') return bool(in >> text);
    in.get();
    text.clear();
    char c;
    while (in.get(c)) {
        if (c == '"') return true;
        if (c == '\\' && !in.get(c)) return false;
        text += c;
    }
    return false;
}

#ifdef _WIN32
static std::wstring pathName(const string& name) {
    int n = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, name.c_str(), -1, nullptr, 0);
    if (n == 0) return L"";
    vector<wchar_t> buffer(n);
    MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, name.c_str(), -1, buffer.data(), n);
    return buffer.data();
}

static bool replaceFile(const string& temp, const string& file) {
    return MoveFileExW(pathName(temp).c_str(), pathName(file).c_str(),
                       MOVEFILE_REPLACE_EXISTING) != 0;
}
#else
static string pathName(const string& name) {
    return name;
}

static bool replaceFile(const string& temp, const string& file) {
    return std::rename(temp.c_str(), file.c_str()) == 0;
}
#endif

static void writeGame(std::ostream& out, const Game& game) {
    const Options& o = game.options;
    out << game.id << ' ' << game.owner << ' ' << o.level << ' ' << o.player << ' '
        << o.limit << ' ' << o.target << ' ' << saveText(o.setup) << ' '
        << saveText(game.steps) << ' ' << game.result << ' ' << game.ending << ' '
        << game.elapsed << ' ' << game.remaining << ' ' << game.hints << ' '
        << game.undos << ' ' << game.left << ' ' << game.right << ' '
        << game.favorite << ' ' << saveText(game.date) << ' ' << saveText(game.note) << '\n';
}

static bool parseGame(std::istream& in, Game& game) {
    Options& o = game.options;
    if (!(in >> game.id >> game.owner >> o.level >> o.player >> o.limit >> o.target))
        return false;
    if (!readText(in, o.setup) || !readText(in, game.steps)) return false;
    if (!(in >> game.result >> game.ending >> game.elapsed >> game.remaining
             >> game.hints >> game.undos >> game.left >> game.right >> game.favorite))
        return false;
    if (!readText(in, game.date) || !readText(in, game.note)) return false;
    string extra;
    return !(in >> extra) && game.valid();
}

bool Library::existsPlayer(int id) const {
    for (const Profile& p : profiles) if (p.id == id) return true;
    return false;
}

Profile& Library::current() {
    for (Profile& p : profiles) if (p.id == active) return p;
    return profiles.front();
}

const Game* Library::draft() const {
    for (const auto& game : drafts) if (game.owner == active) return &game;
    return nullptr;
}

Game* Library::find(int id) {
    for (auto& game : games) if (game.id == id && game.owner == active) return &game;
    return nullptr;
}

bool Library::load() {
    profiles.clear();
    drafts.clear();
    games.clear();
    warning.clear();
    locked = false;
    active = nextId = 1;
    errno = 0;
    std::ifstream input(pathName(file).c_str());
    if (!input && errno == ENOENT) {
        profiles.push_back(Profile{});
        return true;
    }
    string header;
    int errors = 0;
    if (!(input >> header >> active >> nextId) || header != "YIZHI_1" || nextId < 1) {
        profiles.push_back(Profile{});
        locked = true;
        warning = "无法读取玩家数据，已保护原文件。";
        return false;
    }
    string row;
    std::getline(input, row);
    while (std::getline(input, row)) {
        if (row.empty()) continue;
        std::istringstream in(row);
        char kind = 0;
        in >> kind;
        if (kind == 'P') {
            Profile p;
            bool ok = (in >> p.id >> p.avatar >> p.theme) && readText(in, p.nickname);
            if (!ok || p.id <= 0 || p.id >= 1000000 || existsPlayer(p.id) ||
                p.nickname.empty() || p.nickname.size() > 64 ||
                p.theme < 0 || p.theme > 2 || p.avatar < 0 || p.avatar >= 6) {
                errors++;
            } else {
                profiles.push_back(p);
            }
            continue;
        }

        Game game;
        if (!parseGame(in, game) || !existsPlayer(game.owner)) {
            errors++;
            continue;
        }

        if (kind == 'G' && game.finished() && game.id > 0 && game.id < 100000000) {
            bool repeat = false;
            for (const Game& old : games) {
                if (old.id == game.id) repeat = true;
            }
            if (repeat) errors++;
            else {
                games.push_back(game);
                if (nextId <= game.id) nextId = game.id + 1;
            }
        } else if (kind == 'S' && !game.finished() && game.id == 0) {
            bool repeat = false;
            for (const Game& saved : drafts) {
                if (saved.owner == game.owner) repeat = true;
            }
            if (repeat) errors++;
            else drafts.push_back(game);
        } else {
            errors++;
        }
    }
    if (profiles.empty()) {
        profiles.push_back(Profile{});
        ++errors;
    }
    if (!existsPlayer(active)) active = profiles.front().id;
    if (input.bad() || errors || nextId > 100000000) {
        locked = true;
        warning = "存档存在异常，已加载有效行并暂停写入。";
    }
    return !locked;
}

bool Library::commit() {
    if (locked) return false;
    const string temp = file + ".tmp";
    std::ofstream out(pathName(temp).c_str(), std::ios::trunc);
    if (out) {
        out << "YIZHI_1 " << active << ' ' << nextId << '\n';
        for (const auto& p : profiles)
            out << "P " << p.id << ' ' << p.avatar << ' ' << p.theme << ' '
                << saveText(p.nickname) << '\n';
        for (const auto& g : games) {
            out << "G ";
            writeGame(out, g);
        }
        for (const auto& g : drafts) {
            out << "S ";
            writeGame(out, g);
        }
        out.close();
        if (out) {
            if (replaceFile(temp, file)) {
                warning.clear();
                return true;
            }
        }
    }
    warning = "保存失败，请检查目录写入权限。";
    return false;
}

void Library::discardDraft() {
    for (size_t i = 0; i < drafts.size(); i++) {
        if (drafts[i].owner == active) {
            drafts.erase(drafts.begin() + i);
            return;
        }
    }
}

bool Library::remember(Game& game) {
    if (locked || game.id || game.owner != active || !game.valid()) return false;
    discardDraft();
    if (game.finished()) {
        game.id = nextId++;
        games.push_back(game);
    } else drafts.push_back(game);
    return commit();
}

bool Library::switchProfile(int id) {
    if (!existsPlayer(id)) return false;
    int previous = active;
    active = id;
    if (commit()) return true;
    active = previous;
    return false;
}

bool Library::changeProfile(int id, string nickname) {
    auto first = nickname.find_first_not_of(" \t");
    if (first == string::npos || nickname.size() > 64) return false;
    if (nickname.find_first_of("\n\r") != string::npos) return false;
    nickname = nickname.substr(first, nickname.find_last_not_of(" \t") - first + 1);
    int newId = 1;
    for (const auto& p : profiles) {
        if (p.id != id && nickname == p.nickname) return false;
        newId = std::max(newId, p.id + 1);
    }
    if (!id) {
        Profile player;
        player.id = newId;
        player.nickname = nickname;
        profiles.push_back(player);
        if (switchProfile(newId)) return true;
        profiles.pop_back();
        return false;
    }
    if (id != active) return false;
    Profile previous = current();
    current().nickname = nickname;
    if (commit()) return true;
    current() = previous;
    return false;
}

bool Library::removeGame(int id) {
    for (size_t i = 0; i < games.size(); i++) {
        if (games[i].owner != active || games[i].id != id) continue;
        Game old = games[i];
        games.erase(games.begin() + i);
        if (commit()) return true;
        games.insert(games.begin() + i, old);
        return false;
    }
    return false;
}

Stats Library::stats() const {
    Stats s;
    for (const auto& g : games) if (g.owner == active) s.add(g);
    return s;
}

static bool shouldSwap(const Game& a, const Game& b, int order) {
    if (order == 2 && a.elapsed != b.elapsed) return a.elapsed < b.elapsed;
    if (order == 1) {
        if (a.date == b.date) return a.id > b.id;
        return a.date > b.date;
    }
    if (a.date == b.date) return a.id < b.id;
    return a.date < b.date;
}

vector<int> Library::search(const Filter& f) const {
    vector<Game> matches;
    for (const Game& game : games) {
        if (game.owner == active && f.accepts(game)) matches.push_back(game);
    }

    for (size_t i = 1; i < matches.size(); i++) {
        size_t j = i;
        while (j > 0 && shouldSwap(matches[j - 1], matches[j], f.sort)) {
            std::swap(matches[j - 1], matches[j]);
            j--;
        }
    }

    vector<int> ids;
    for (const Game& game : matches) ids.push_back(game.id);
    return ids;
}

bool Library::identical(const Game& g) const {
    for (const auto& old : games)
        if (old.owner == active && old.steps == g.steps && old.date == g.date &&
            old.options.level == g.options.level && old.options.player == g.options.player &&
            old.result == g.result) return true;
    return false;
}

bool Library::exportGame(int id, const string& target) {
    const Game* game = find(id);
    if (!game) return false;
    std::ofstream out(pathName(target).c_str());
    if (!out) return false;
    out << "YIZHI_GAME_1\n";
    writeGame(out, *game);
    out.close();
    return bool(out);
}

int Library::importGames(const string& source) {
    if (locked) return -1;
    std::ifstream in(pathName(source).c_str());
    string line;
    if (!std::getline(in, line) || line != "YIZHI_GAME_1") return -1;
    int count = 0;
    while (std::getline(in, line)) {
        std::istringstream row(line);
        Game game;
        if (!parseGame(row, game) || !game.finished() || identical(game)) continue;
        game.id = nextId++;
        game.owner = active;
        games.push_back(game);
        ++count;
    }
    if (count && !commit()) return -1;
    return count;
}
}
