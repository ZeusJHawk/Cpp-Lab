#pragma once
#include "../Board.h"
#include <array>
#include <string>
#include <vector>

namespace studio {
using std::string;
using std::vector;

using Grid = std::array<char, 10>;
using Line = std::array<int, 3>;
constexpr Line lines[] = {{1,2,3},{4,5,6},{7,8,9},{1,4,7},
                          {2,5,8},{3,6,9},{1,5,9},{3,5,7}};

Grid gridOf(const Board& board);
Line winningLine(const Grid& grid, char mark);
char other(char mark);
char winner(const Board& board);
Board position(const string& steps);
bool validSteps(const string& steps);
string compose(const Grid& cells, string& error);
string timeText(int seconds);
string stamp();
string levelName(int level);
string formatPercent(int part, int total);

struct Advice {
    int best = 0;
    std::array<int, 10> score{};
    string reason;
    int nodes = 0;
};

Advice analyze(Board board);
int computerMove(Board board, int level);

struct Options {
    int level = 4;
    char player = 'X';
    int limit = 0;
    int target = 1;
    string setup;
};

struct Game {
    Options options;
    string steps;
    string date;
    string note;
    int id = 0;
    int owner = 1;
    int elapsed = 0;
    int remaining = 0;
    int hints = 0;
    int undos = 0;
    int left = 0;
    int right = 0;
    char result = '-';
    int ending = 0;
    bool favorite = false;
    bool custom() const { return !options.setup.empty(); }
    bool local() const { return options.level == 0; }
    bool finished() const { return result != '-'; }
    bool assisted() const { return hints > 0 || undos > 0; }
    bool won() const { return result == options.player; }
    bool seriesOver() const;
    string outcome() const;
    string mode() const;
    bool valid() const;
};

class Session {
public:
    Game game;
    Board board;
    void start(Options options, int owner, int left = 0, int right = 0);
    void resume(const Game& saved);
    bool nextRound();
    bool isComputer() const;
    bool play(int pos);
    bool canUndo() const;
    bool undo();
    bool redo();
    bool canRedo() const { return !future.empty() && !game.finished(); }
    void passTime(int seconds);
    void concede(int cause);
private:
    vector<string> future;
    void finish(char result, int cause);
};

struct Profile {
    int id = 1;
    int avatar = 0;
    string nickname = "小棋手";
    int theme = 0;
};

struct Stats {
    int wins = 0, draws = 0, losses = 0;
    int seconds = 0, hints = 0, streak = 0, longest = 0;
    int local = 0, custom = 0, helped = 0;
    std::array<int, 5> byLevel{}, wonLevel{};
    std::array<int, 10> opening{};
    std::array<int, 2> side{}, wonSide{};
    int total() const { return wins + draws + losses; }
    void add(const Game& game);
};

struct Filter {
    int level = -1;
    int result = 0;
    int sort = 0;
    bool starred = false;
    string query;
    bool accepts(const Game& game) const;
};

class Library {
public:
    explicit Library(string path = "players.dat") : file(path) {}
    vector<Profile> profiles;
    vector<Game> games;
    vector<Game> drafts;
    int active = 1;
    int nextId = 1;
    string warning;
    bool load();
    bool commit();
    Profile& current();
    const Game* draft() const;
    Game* find(int id);
    bool remember(Game& game);
    bool changeProfile(int id, string nickname);
    bool switchProfile(int id);
    bool removeGame(int id);
    Stats stats() const;
    vector<int> search(const Filter& filter) const;
    bool exportGame(int id, const string& target);
    int importGames(const string& source);
    int importClassic(const string& source);
private:
    string file;
    bool locked = false;
    bool existsPlayer(int id) const;
    bool identical(const Game& game) const;
    void discardDraft();
};
}
