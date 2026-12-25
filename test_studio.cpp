#include "../model/Studio.h"
#include "../AI.h"
#include <cstdio>
#ifdef _WIN32
#include <direct.h>
#else
#include <sys/stat.h>
#include <unistd.h>
#endif
#include <fstream>
#include <iterator>
#include <chrono>
#include <set>
#include <iostream>

void check(bool ok,const std::string& message);

namespace studio {
static int referenceScore(Board& board) {
    Result state = board.result();
    if (state == Result::Draw) return 0;
    if (state != Result::Playing) return -1;
    int best = -2;
    for (int pos : board.legalMoves()) {
        board.place(pos);
        int score = -referenceScore(board);
        board.undo();
        if (score > best) best = score;
    }
    return best;
}

static void inspect(Board& board, std::set<Grid>& known, int& scores) {
    Grid grid=gridOf(board);
    if (!known.insert(grid).second) return;
    string error;
    string seed=compose(grid,error);
    if (winner(board)!='-') {
        check(!error.empty(),"reject ended editor grid");
        return;
    }
    check(error.empty() && gridOf(position(seed))==grid,"custom round trip");
    Advice advice=analyze(board);
    AI computer(board.turn());
    auto before=board.moves();
    check(computer.bestMove(board)==advice.best && before==board.moves(),"undo");
    int value=referenceScore(board);
    check(board.isLegal(advice.best) && advice.score[advice.best]==value,"advice optimum");
    for (int level=1;level<=4;++level)
        check(board.isLegal(computerMove(board,level)),"legal AI response");
    for (int p:board.legalMoves()) {
        board.place(p);
        int expected=-referenceScore(board);
        check(advice.score[p]==expected,"per-cell score");
        ++scores;
        inspect(board,known,scores);
        board.undo();
    }
}

static void testSearch() {
    std::set<Grid> known;
    int scores=0;
    Board b;
    inspect(b,known,scores);
    check(known.size()==5478,"all reachable boards");
    Grid invalid{};
    invalid[9]='O';
    string error;
    compose(invalid,error);
    check(!error.empty(),"reject too many O");
    invalid[1]='X';
    invalid[2]='X';
    invalid[4]='X';
    compose(invalid,error);
    check(!error.empty(),"reject too many X");
    check(!validSteps("142536") && !validSteps("11") && !validSteps("0"),"illegal notation");
    for (int level=2;level<=4;++level) {
        check(computerMove(position("152"),level)==3,"forced defence");
        check(computerMove(position("1425"),level)==3,"forced win");
    }
    std::cout<<"PASS  all 5478 editor boards, 4 levels and "<<scores<<" individual hint scores\n";
}

static void testMatch() {
    Session s;
    Options opt;
    opt.limit=15;
    s.start(opt,1);
    check(s.play(1) && s.isComputer(),"human move");
    check(!s.canUndo() && s.play(computerMove(s.board,s.game.options.level)),"computer turn");
    check(s.game.steps=="15","center response");
    check(s.undo() && s.game.steps.empty(),"undo round");
    check(s.redo() && s.game.steps=="15","restore original response");
    check(s.undo() && s.play(2) && !s.canRedo(),"discard redo on new move");
    s.play(computerMove(s.board,s.game.options.level));
    s.passTime(14);
    check(!s.game.finished() && s.game.remaining==1,"countdown");
    s.passTime(1);
    check(s.game.ending==2 && s.game.result=='O' && s.game.valid(),"timeout");
    check(s.nextRound() && s.isComputer(),"alternate starter");
    s.play(computerMove(s.board,s.game.options.level));
    check(!s.canUndo(),"cannot undo AI opening");
    s.concede(1);
    check(s.game.result=='X' && s.game.ending==1 && s.game.valid(),"resign");
    opt.setup="152";
    opt.player='O';
    s.start(opt,2);
    check(!s.canUndo() && s.play(3) && s.play(computerMove(s.board,s.game.options.level)),"seeded game");
    check(s.undo() && !s.canUndo() && s.game.steps=="152","seed floor");
    opt=Options{};
    opt.level=0;
    opt.target=2;
    s.start(opt,1);
    s.play(9);
    check(s.undo() && s.redo() && s.game.steps=="9","local undo and redo");
    s.undo();
    for (char c:string("14253")) check(s.play(c-'0'),"play local");
    check(s.game.left==1 && !s.game.seriesOver(),"series first win");
    s.nextRound();
    for (char c:string("123546879")) s.play(c-'0');
    check(s.game.left==1 && s.game.right==0 && s.game.result=='D',"draw score");
    s.nextRound();
    for (char c:string("14253")) s.play(c-'0');
    check(s.game.left==2 && s.game.seriesOver(),"series winner");
    std::cout<<"PASS  undo/redo, timers, resignation, alternating sides, series, custom start\n";
}

static string fileContents(const string& file) {
    std::ifstream in(file, std::ios::binary);
    return string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

static void testFiles() {
    auto stamp=std::chrono::steady_clock::now().time_since_epoch().count();
    string dir="test-players-"+std::to_string(stamp);
#ifdef _WIN32
    check(_mkdir(dir.c_str())==0,"fresh data folder");
#else
    check(mkdir(dir.c_str(),0700)==0,"fresh data folder");
#endif
    string file=dir+"/players.dat";
    Library db(file);
    check(db.load() && db.active==1,"default");
    Session round;
    round.start(Options{},1);
    round.play(1);
    check(db.remember(round.game),"save pending");
    check(db.changeProfile(0,"小林") && !db.draft(),"new profile");
    check(!db.changeProfile(0,"小林") && !db.changeProfile(0,"  "),"reject duplicates");
    check(db.changeProfile(2,"小林同学"),"rename player");
    check(db.commit(),"profile saved");
    check(db.importClassic("tests/sample_games.txt")==5,"legacy import");
    check(db.importClassic("tests/sample_games.txt")==0,"legacy duplicates");
    string oldFile=dir+"/games.txt";
    {
        std::ofstream out(oldFile);
        out << "1 X random 1,5,2,6,3 XWin duplicate id\n"
            << "6 X random 1,1,2,5,3 XWin occupied\n"
            << "7 X random 1,4,2,5,3,6 XWin after win\n"
            << "8 X random 1,4,2,5,3 OWin wrong result\n"
            << "9 X random 1,4,2,5, XWin bad format\n"
            << "10 X random 1,4,2 Draw unfinished\n"
            << "bad data\n";
    }
    check(db.importClassic(oldFile)==0,"ignore invalid records");
    std::remove(oldFile.c_str());
    check(db.stats().wins==2 && db.stats().total()==4 && db.stats().local==1,"stats");
    Game* g=db.find(2);
    check(g!=nullptr,"find by id");
    g->favorite=true;
    g->note="看 \"中心\" \\ 防守";
    check(db.commit(),"edit");
    string path=dir+"/sample.yizhi";
    check(db.exportGame(2,path) && db.importGames(path)==0,"export/dedup");
    Library restored(file);
    check(restored.load() && restored.current().nickname=="小林同学" && restored.active==2,"profile reload");
    check(restored.find(2) && restored.find(2)->note==g->note,"escaped text round trip");
    Filter filter;
    filter.starred=true;
    filter.query="中心";
    filter.level=4;
    check(restored.search(filter)==vector<int>{2},"favorite search");
    check(restored.switchProfile(1) && restored.draft() && restored.draft()->steps=="1","resume");
    check(!restored.find(2) && restored.stats().total()==0,"isolation");
    check(restored.importGames(path)==1 && restored.games.back().owner==1,"another profile");
    Session s;
    s.resume(*restored.draft());
    s.play(computerMove(s.board,s.game.options.level));
    s.concede(1);
    check(restored.remember(s.game) && !restored.draft(),"finish clears draft");
    int id=s.game.id;
    check(!restored.remember(s.game) && restored.removeGame(id) && !restored.find(id),"remove");
    { std::ofstream damaged(file,std::ios::app); damaged<<"G garbage\n"; }
    auto original=fileContents(file);
    Library damaged(file);
    check(!damaged.load() && !damaged.commit() && original==fileContents(file),"protect corrupt data");
    std::remove(path.c_str());
    std::remove(file.c_str());
#ifdef _WIN32
    _rmdir(dir.c_str());
#else
    rmdir(dir.c_str());
#endif
    std::cout<<"PASS  profiles, drafts, names, notes, filter, export, import and damaged data\n";
}
}

void testStudio() {
    studio::testSearch();
    studio::testMatch();
    studio::testFiles();
}
