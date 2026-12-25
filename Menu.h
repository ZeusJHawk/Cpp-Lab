#pragma once
#include "../model/Studio.h"

namespace studio {
string readLine(const string& prompt);
int readNumber(const string& prompt, int low, int high);
bool confirm(const string& prompt);
void title(const string& name);
void help();
void showSteps(const string& steps);
void showAdvice(const Board& board, bool allScores);
void newGame(Library& db, bool local, string setup = "");
void resumeGame(Library& db);
void historyMenu(Library& db);
void replay(const Game& game);
void reviewGame(const Game& game);
void saveExercise(int player, const string& steps);
void exerciseMenu(Library& db);
void playerMenu(Library& db);
void statistics(Library& db);
void customMenu(Library& db);
void studyMenu();
void fileMenu(Library& db);
}
