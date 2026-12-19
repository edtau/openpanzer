#include "view.hpp"
#include <fstream>
#include <sstream>
#include <iostream>
#include <stdexcept>
using namespace front;
#define CHECK(test) do{if(!(test))throw std::runtime_error(std::to_string(__LINE__)+" " #test);}while(false)

static const string delta=R"(front 1 4 9 2
title Ådalen
brief Bevara förbindelsen
map 7 5
...~...
...~...
.T.=...
...~...
...~...
side 0 A3 Väst
side 1 G3 Öst
site D3 2 Bron
village E4
district B3 400 2 2 1
district E4 160 4 4 0
type i foot 3 2 3 5 5 Vakt
unit 0 i C3
profile C3 1 80 0
unit 0 i C2
unit 0 i A3
unit 1 i D3
unit 1 i G3
)";
static Scenario parse(const string& raw){
    std::istringstream input(raw);return Scenario::read(input);
}
static void snap(App& app,string name){
    auto surface=cairo_image_surface_create(CAIRO_FORMAT_ARGB32,W,H);
    auto c=cairo_create(surface);
    app.draw(c);
    if(getenv("PREVIEWS"))CHECK(!cairo_surface_write_to_png(surface,("../"+name+".png").c_str()));
    cairo_destroy(c);cairo_surface_destroy(surface);
}
static int census(const Game& g){
    int total=g.civil.sheltered+g.travelling()+g.civil.camps[0]+g.civil.camps[1];
    for(auto& t:g.towns)if(t.people>=0){
        CHECK(t.patients>=0 && t.patients<=t.people && t.food>=0 && t.water>=0);
        total+=t.people;
    }
    return total;
}
static void roundEnd(Session& a){
    CHECK(a.play({Op::end}) && a.play({Op::end}));
}
int main(){
    auto s=parse(delta);
    CHECK(parse(s.write()).write()==s.write());
    for(auto bad:{"district B3 1 1 1 1","district E3 1 1 1 1","district B3 0 1 1 0","district F1 1 1 1 2"}){
        bool failed=false;
        try{parse(delta+bad);}catch(std::runtime_error&){failed=true;}
        CHECK(failed);
    }
    int bridge=s.pos("D3"),town=s.pos("B3"),village=s.pos("E4");
    Session a(s);auto& g=a.game;
    CHECK(census(g)==560 && g.towns[town].hospital);
    CHECK(!a.play({Op::repair,0,bridge}) && !a.play({Op::aid,2,village}));
    CHECK(!a.play({Op::aid,2,-1}) && !a.play({Op::treat,2,town}));
    CHECK(a.play({Op::attack,0,3}) && !g.blocked(bridge));
    CHECK(a.play({Op::attack,1,3}) && g.blocked(bridge));
    CHECK(g.legacy().repairsDue==2 && g.civil.reputation[0]==-4);
    roundEnd(a);
    CHECK(g.score[1]==0);
    // Remove traffic so only bridge condition affects each path check.
    Game crossing=g;
    crossing.units[3].hp=0;crossing.survey();
    CHECK(crossing.routes(0).cost[bridge]<0 && crossing.supplyMap(0)[bridge]<0);
    crossing.columns.push_back({s.pos("E3"),10,0,true});
    CHECK(crossing.apply({Op::end}) && crossing.apply({Op::end}));
    CHECK(crossing.columns.front().pos==s.pos("E3"));
    CHECK(crossing.apply({Op::repair,1,bridge}));
    CHECK(crossing.routes(0).cost[bridge]>0 && crossing.supplyMap(0)[bridge]>=0);
    CHECK(crossing.apply({Op::end}) && crossing.apply({Op::end}));
    CHECK(crossing.columns.front().pos==s.pos("C3"));
    CHECK(crossing.apply({Op::end}) && crossing.apply({Op::end}));
    CHECK(crossing.civil.sheltered>=10 && crossing.civil.reputation[0]==2);
    CHECK(a.play({Op::repair,1,bridge}) && g.stock[0]==4 && !g.blocked(bridge));
    CHECK(a.undo() && g.blocked(bridge) && g.stock[0]==5);
    Session load(s);
    CHECK(load.restore(a.serialize()) && load.game.blocked(bridge));
    CHECK(!load.restore("JF3 0 1\n8 0 15\n"));
    CHECK(load.restore("JF3 0 2\n1 0 3\n1 1 3\n") && !load.game.blocked(bridge));
    CHECK(!load.play({Op::aid,2,town}));
    auto urban=s;
    urban.units[3].pos=town;
    Game city(urban);
    CHECK(city.apply({Op::attack,0,3}));
    CHECK(city.towns[town].patients==40 && city.towns[town].people==300);
    CHECK(city.resistance(town,0) && city.cover(town)==1 && !city.resistance(town,1));
    Game supply=city;
    supply.units[3].hp=0;
    CHECK(supply.supplyMap(0)[town]<0);
    CHECK(supply.apply({Op::aid,2,town}) && supply.supplyMap(0)[town]>=0);
    CHECK(supply.towns[town].patients==15 && !supply.resistance(town,0));
    CHECK(supply.apply({Op::end}) && supply.apply({Op::end}));
    CHECK(supply.towns[town].patients==0 && census(supply)==560);
    CHECK(city.apply({Op::attack,1,3}) && city.cover(town)==0);
    city.units[2].hp=5;
    CHECK(!city.apply({Op::treat,2,town}) && census(city)==560);
    Game care(s);care.units[2].hp=6;
    CHECK(care.apply({Op::treat,2,town}) && care.units[2].hp==9 && care.towns[town].water==1);
    care.stock[0]=0;CHECK(!care.apply({Op::aid,0,town}));
    Session hungry(s);roundEnd(hungry);roundEnd(hungry);
    CHECK(hungry.game.towns[town].water==0 && hungry.game.civil.sheltered==100);
    CHECK(census(hungry.game)==560);
    string shortMap=delta;shortMap.replace(8,1,"1");
    Campaign campaign({shortMap,shortMap,shortMap});
    Session war(campaign.current());
    CHECK(war.play({Op::attack,0,3}) && war.play({Op::attack,1,3}));
    roundEnd(war);
    CHECK(campaign.advance(war));
    CHECK(war.game.stock[0]==3 && war.game.towns[town].trust[0]==46);
    CHECK(war.play({Op::aid,2,town}));
    auto saved=campaign.save(war);
    std::istringstream in(saved);
    Session resumed(s);
    auto copy=Campaign::load(in,resumed);
    CHECK(copy->save(resumed)==saved && resumed.game.stock[0]==2);
    CHECK(resumed.undo() && resumed.game.stock[0]==3 && resumed.game.civil.reputation[0]==-4);
    roundEnd(resumed);CHECK(copy->advance(resumed));
    roundEnd(resumed);
    copy->points={4,0};resumed.game.winner=1;
    resumed.game.civil.reputation={-5,5};
    auto final=copy->standings(resumed.game);
    CHECK(final[0]==4 && final[1]==5 && copy->standings(resumed.game)==final);
    string exodus=shortMap;
    exodus.replace(exodus.find("unit 0 i C2"),11,"unit 0 i E4");
    Campaign migration({exodus,shortMap,shortMap});
    Session evac(migration.current());
    CHECK(evac.play({Op::rescue,1}) && evac.game.travelling()==160);
    roundEnd(evac);
    CHECK(evac.game.legacy().camps[0]==160 && census(evac.game)==560);
    CHECK(migration.advance(evac) && evac.game.civil.camps[0]==160);
    CHECK(evac.play({Op::shelter,2,s.base[0]}));
    roundEnd(evac);
    CHECK(migration.advance(evac));
    std::istringstream data(migration.save(evac));
    Session welcome(s);
    auto third=Campaign::load(data,welcome);
    CHECK(third->finalStage() && welcome.game.civil.camps[0]==0);
    CHECK(welcome.game.civil.sheltered==160 && census(welcome.game)==720);
    CHECK(welcome.game.civil.reputation[0]==3);
    Campaign old({shortMap,shortMap});Session past(old.current());
    CHECK(past.restore("JF3 0 0\n"));roundEnd(past);
    CHECK(old.advance(past) && past.game.rules==3);
    std::istringstream previous(old.save(past));
    auto legacy=Campaign::load(previous,past);CHECK(past.game.rules==3 && legacy->finalStage());
    App app({delta},"/dev/null/mock");
    for(auto name:{"01-vadet","02-heden","03-hamn"}){
        std::ifstream src("campaign/"+string(name)+".front");
        app.missions.emplace_back(std::istreambuf_iterator<char>(src),std::istreambuf_iterator<char>());
    }
    app.startCampaign();app.key('c');snap(app,"Civilrapport04");
    CHECK(app.overlay==civilians);
    auto& battle=app.session.game;
    int pos=battle.s->pos("B3");
    CHECK(battle.canCivil({Op::aid,app.selected,pos}));
    for(auto button:app.buttons)if(button.action==relief+pos){
        app.click(button.x+5,button.y+5);break;
    }
    CHECK(!app.overlay && battle.stock[0]==4 && battle.towns[pos].food==5);
    app.key('u');CHECK(battle.stock[0]==5);
    int population=census(battle);
    while(battle.turn<2 && battle.winner<0){
        CHECK(app.session.play(battle.think()));
        CHECK(census(battle)==population);
    }
    app.selected=-1;app.selectNext();app.notice.clear();
    app.key('c');snap(app,"Civilt04");
    app.action(refugees);snap(app,"Flykt04");app.key('c');
    CHECK(!app.overlay);snap(app,"Slag04");
    std::cout<<"Civilian needs, damage, relief, displacement, legacy, UI and political victory OK\n";
}
