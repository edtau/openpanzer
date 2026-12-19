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
enum class Trait { steady, mentor, logistics };
struct Commander {
    string name;
    Trait trait;
    string ability() const;
};
struct Unit {
    int side, type, pos, hp=10, ammo=0;
    bool moved=false, done=false, dug=false;
    bool watching=false, scanning=false;
    int morale=80, xp=0, isolated=0, core=0, captured=0;
    bool veteran() const { return xp>=6; }
    bool panic() const { return morale<=20; }
    string state() const;
    int bonus() const {return int(veteran())-int(morale<45);}
};
struct Site {
    int pos, points, owner=-1;
    string name;
};
struct District {
    int pos, residents, food, water;
    bool hospital;
};
struct CivilRecord {
    std::array<int,2> reputation{}, camps{};
    int sheltered=0, repairsDue=0;
};
struct Town {
    int people=-1, food=0, water=0, damage=0, patients=0;
    bool hospital=false;
    std::array<int,2> trust{50,50};
};
struct Column {
    int pos, people, destination;
    bool escorted;
};
struct Scenario {
    vector<District> districts;
    CivilRecord inherited; // Rebuilt by replay, never read from a map file.
    string title, brief;
    string side[2];
    Commander leaders[2]={{"Liv Berg",Trait::steady},{"Nils Falk",Trait::mentor}};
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
    bool clearLine(int a,int b) const;
    int cost(int p, int type) const;
    int cover(int p) const;
    string terrain(int p) const;
    string write() const;
    static Scenario read(std::istream&);
};
enum class Op { move, attack, hold, rescue, end, scan, ambush, rally, aid, repair, treat, shelter };
struct Order { Op op; int id=-1, target=-1; };
struct Paths {
    vector<int> cost, prev;
    vector<int> path(int target) const;
};
struct Damage { int hit=0, counter=0; };
struct Contact {
    int pos=-1, type=-1, turn=0;
};
struct Intel {
    vector<unsigned char> light, visible;
    vector<Contact> last;
    vector<string> messages;
};
struct Game {
    const Scenario *s;
    vector<Unit> units;
    vector<Site> sites;
    vector<int> villages;
    int turn=1, active=0, winner=-1; // -1 ongoing, 2 tie
    bool timeLimit=false;
    std::array<int,2> score{};
    vector<string> log;
    std::array<Intel,2> intel;
    bool fog=true, locked=false;
    CivilRecord civil;
    vector<Town> towns; // One slot per hex, including bridges.
    vector<Column> columns;
    std::array<int,2> stock{};
    int rules=4;
    int cover(int p) const;
    bool blocked(int p) const;
    bool resistance(int p,int side) const;
    bool canCivil(Order o) const;
    int travelling() const;
    int politicalBonus(int side) const;
    CivilRecord legacy() const;
    bool rallied=false;
    std::array<int,2> prisoners{}, retreats{};
    explicit Game(const Scenario&,bool fog=true,int version=4);
    bool canRally(int id) const;
    int rallyValue() const;
    int retreatRoute(int id) const;
    bool surrounded(int id) const;
    Game observed(int viewer) const;
    void survey();
    bool canScan(int id) const;
    bool canAmbush(int id) const;
    int sight(const Unit& u) const;
    Game(Scenario&&,bool=true,int=4)=delete;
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
    void initCivil();
    void impactAt(int pos,int attacker);
    void dispatch(int pos,int side,bool escorted);
    void civilRound();
    void civilOrder(Order o);
    void report(const string& event,int audience=-1);
    void pressure(int id,int damage,bool surprise=false);
    void promote(int id,int points);
    void checkDefeat();
    void regroup(const vector<int>& net);
    void move(int id,const vector<int>& path);
    Order plan() const;
    void finish();
    void capture(int id);
};
struct Session {
    Game game;
    vector<Order> history;
    bool humanBoth=false;
    explicit Session(const Scenario& s,bool fog=true):game(s,fog){}
    Session(Scenario&&,bool=true)=delete;
    bool play(Order);
    bool canUndo() const;
    bool undo();
    string serialize() const;
    bool restore(const string&);
};
}
