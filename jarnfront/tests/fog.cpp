#include "view.hpp"
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <algorithm>
using namespace front;
#define CHECK(expr) do{ if(!(expr))throw std::runtime_error(std::to_string(__LINE__)+" " #expr); }while(false)
static const string board=R"(front 1 7 8 0
title Test
brief Test
map 9 5
.........
.........
.........
.........
.........
side 0 A3 Väst
side 1 I3 Öst
site E1 2 Åsen
type i foot 5 1 6 2 4 Vakt
type a gun 2 5 6 1 3 Artilleri
type r scout 4 1 5 1 4 Spanare
unit 0 i B3
unit 1 i F3
)";
static Scenario parse(string raw){
    std::istringstream f(raw);return Scenario::read(f);
}
static string pixels(App& app){
    auto surface=cairo_image_surface_create(CAIRO_FORMAT_ARGB32,W,H);
    auto c=cairo_create(surface);
    app.draw(c);
    cairo_surface_flush(surface);
    string bytes(reinterpret_cast<char*>(cairo_image_surface_get_data(surface)),W*H*4);
    cairo_destroy(c);cairo_surface_destroy(surface);
    return bytes;
}
int main(){
    auto s=parse(board);
    auto p=[&](string a){return s.pos(a);};
    for(auto terrain:{'F','T','^'}){
        s.cells[p("C3")]=terrain;
        CHECK(s.clearLine(p("B3"),p("C3")));
        CHECK(!s.clearLine(p("B3"),p("D3")));
        for(int a=0;a<45;++a)for(int b=0;b<45;++b)
            CHECK(s.clearLine(a,b)==s.clearLine(b,a));
    }
    s.cells[p("C3")]='.';
    s.cells[p("B3")]='^';
    Game high(s);
    CHECK(high.sight(high.units[0])==3 && high.intel[0].light[p("E3")]);
    s.cells[p("B3")]='.';
    // Different hidden placements must leave all displayed pixels and orders unchanged.
    string alternate=board;
    alternate.replace(alternate.find("i F3"),4,"i H4");
    App left({board},"/dev/null/test.jf"), right({alternate},"/dev/null/test.jf");
    auto& a=left.session.game;
    auto& b=right.session.game;
    CHECK(a.routes(0).cost==b.routes(0).cost);
    CHECK(a.observed(0).supplyMap(0)==b.observed(0).supplyMap(0));
    CHECK(a.observed(0).at(p("F3"))==-1 && a.at(p("F3"))==1);
    auto x=a.think(),y=b.think();
    CHECK(x.op==y.op && x.id==y.id && x.target==y.target);
    left.hover=right.hover=p("F3");
    CHECK(pixels(left)==pixels(right));
    left.key('s');right.key('s');CHECK(pixels(left)==pixels(right));
    CHECK(a.apply({Op::end})&&b.apply({Op::end}));
    CHECK(a.apply({Op::hold,1}) && b.apply({Op::hold,1}));
    CHECK(a.observed(0).log.empty() && b.observed(0).log.empty());
    CHECK(pixels(left)==pixels(right));
    Game blocker(s);
    CHECK(blocker.routes(0).cost[p("F3")]>0);
    CHECK(blocker.apply({Op::move,0,p("F3")}));
    CHECK(blocker.units[0].pos==p("E3") && blocker.at(p("F3"))==1 && blocker.locked);
    // A vanished contact can be investigated but cannot be attacked.
    Game memory(s);
    memory.units[1].pos=p("D3");memory.survey();
    CHECK(memory.intel[0].visible[1]);
    memory.units[0].pos=p("A3");memory.survey();
    CHECK(!memory.intel[0].visible[1] && memory.intel[0].last[1].pos==p("D3"));
    CHECK(!memory.preview(0,1).hit);
    auto empty=memory;empty.units[1].pos=p("I3");empty.units[0].pos=p("B3");empty.survey();
    CHECK(empty.intel[0].last[1].pos==-1);
    for(int i=0;i<6;++i)CHECK(memory.apply({Op::end}));
    CHECK(memory.intel[0].last[1].pos==-1);
    // A friendly observer enables indirect fire. Direct fire still needs a line.
    auto battery=s;
    battery.cells[p("C3")]='F';
    battery.units[0].type=1;
    Game blind(battery);
    CHECK(!blind.preview(0,1).hit && !blind.apply({Op::attack,0,1}));
    battery.units.push_back({0,0,p("E4"),10,4});
    Game spotted(battery);
    CHECK(spotted.preview(0,1).hit>0);
    CHECK(spotted.apply({Op::attack,0,1}));
    CHECK(spotted.observed(1).log.back().find("B3")==string::npos);
    battery.types[1].role=Role::foot;
    Game direct(battery);
    CHECK(!direct.preview(0,1).hit);
    // A prepared ambush can kill the final unit before it captures a site.
    auto trap=s;
    trap.units[0].hp=1;
    trap.sites[0].pos=p("E3");
    trap.cells[p("F3")]='T';
    trap.units[1].watching=true;
    Game lethal(trap);
    CHECK(lethal.apply({Op::move,0,p("E3")}));
    CHECK(lethal.winner==1 && lethal.sites[0].owner==-1);
    CHECK(!lethal.units[1].watching && lethal.units[1].ammo==3);
    trap.units[1].watching=false;
    Game wait(trap);
    CHECK(!wait.canAmbush(0) && !wait.canScan(0));
    CHECK(wait.apply({Op::end}) && wait.canAmbush(1));
    CHECK(wait.apply({Op::ambush,1}) && wait.apply({Op::end}));
    CHECK(wait.units[1].watching && wait.apply({Op::end}) && !wait.units[1].watching);
    Game patrol(trap);patrol.units[0].type=2;patrol.units[1].watching=true;patrol.survey();
    CHECK(!patrol.intel[0].visible[1]);
    CHECK(patrol.apply({Op::move,0,p("E3")}));
    CHECK(patrol.units[0].hp==1 && patrol.intel[0].visible[1]);
    Session original(s);
    CHECK(original.play({Op::move,0,p("D3")}) && !original.canUndo());
    CHECK(original.play({Op::hold,0}) && original.undo() && !original.undo());
    Session reload(s);CHECK(reload.restore(original.serialize()) && !reload.canUndo());
    CHECK(!reload.restore("JF2 0 1\n5 0 -1\n") && !reload.restore("JF1 0 1\n6 0 -1\n"));
    std::cout<<"Fog, line of sight, projection, memory, ambush and replay OK\n";
}
