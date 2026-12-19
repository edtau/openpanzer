#pragma once
#include <array>
#include <istream>
#include <string>
#include <vector>
namespace front {
using std::string;
using std::vector;
enum class Role { foot, armor, gun, scout };
struct Type {
    string name;
    Role role;
    int speed, range, attack, defense, ammo;
};
struct Unit {
    int side, type, pos, hp=10, ammo=0;
    bool moved=false, done=false, dug=false;
};
struct Site {
    int pos, points, owner=-1;
    string name;
};
struct Scenario {
    string title, brief;
    string side[2];
    int width=0, height=0, rounds=0, supply=0, rescue=0;
    int base[2]={-1,-1};
    string cells;
    vector<Type> types;
    vector<Unit> units;
    vector<Site> sites;
    vector<int> villages;
    int pos(string coord) const;
    string coord(int p) const;
    vector<int> around(int p) const;
    int distance(int a, int b) const;
    int cost(int p, int type) const;
    int cover(int p) const;
    string terrain(int p) const;
    string write() const;
    static Scenario read(std::istream&);
};
enum class Op { move, attack, hold, rescue, end };
struct Order { Op op; int id=-1, target=-1; };
struct Paths {
    vector<int> cost, prev;
    vector<int> path(int target) const;
};
struct Damage { int hit=0, counter=0; };
struct Game {
    const Scenario *s;
    vector<Unit> units;
    vector<Site> sites;
    vector<int> villages;
    int turn=1, active=0, winner=-1; // -1 ongoing, 2 tie
    bool timeLimit=false;
    std::array<int,2> score{};
    vector<string> log;
    explicit Game(const Scenario&);
    Game(Scenario&&)=delete;
    int at(int p) const;
    bool ready(int id) const;
    int zone(int p, int enemy) const;
    vector<int> supplyMap(int side) const;
    Paths routes(int id) const;
    Damage preview(int id,int opponent) const;
    bool canRescue(int id) const;
    bool apply(Order);
    Order think() const;
    private:
    void finish();
    void capture(int id);
};
struct Session {
    Game game;
    vector<Order> history;
    bool humanBoth=false;
    explicit Session(const Scenario& s):game(s){}
    Session(Scenario&&)=delete;
    bool play(Order);
    bool undo();
    string serialize() const;
    bool restore(const string&);
};
}
