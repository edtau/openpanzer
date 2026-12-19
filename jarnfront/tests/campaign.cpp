#include "view.hpp"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <unistd.h>
namespace fs=std::filesystem;
using namespace front;
#define CHECK(test) do{if(!(test))throw std::runtime_error(std::to_string(__LINE__)+" " #test);}while(false)
static const string trap=R"(front 1 1 4 0
title Risk
brief Test
map 6 5
......
......
......
......
......
side 0 A3 Blå
side 1 F3 Röd
site C3 1 Torget
type i foot 3 1 6 2 4 Vakt
unit 0 i B3
profile B3 1 75 4
unit 0 i D3
unit 0 i B2
unit 0 i C2
unit 1 i C3
profile C3 1 32 1
unit 1 i F3
)";
static Scenario parse(string raw){
    std::istringstream input(raw);
    return Scenario::read(input);
}
static string readFile(string path){
    std::ifstream in(path);CHECK(in.good());
    return string(std::istreambuf_iterator<char>(in),{});
}
static void snap(App& app,string name){
    auto surf=cairo_image_surface_create(CAIRO_FORMAT_ARGB32,W,H);
    auto c=cairo_create(surf);
    app.draw(c);
    if(getenv("PREVIEWS"))CHECK(!cairo_surface_write_to_png(surf,("../"+name+".png").c_str()));
    cairo_destroy(c);cairo_surface_destroy(surf);
}
static void duel(Session& session){
    while(session.game.winner<0){
        CHECK(session.play(session.game.think()));
        CHECK(session.history.size()<8000);
    }
}
int main(){
    auto s=parse(trap);
    Session ordinary(s);
    CHECK(ordinary.game.surrounded(4));
    auto prediction=ordinary.game.preview(0,4);
    CHECK(ordinary.play({Op::attack,0,4}));
    CHECK(ordinary.game.units[4].hp==0);
    CHECK(ordinary.game.prisoners[0]==10-prediction.hit);
    CHECK(ordinary.game.units[4].captured==ordinary.game.prisoners[0]);
    CHECK(ordinary.game.units[0].veteran() && !ordinary.undo());
    Session past(s);
    CHECK(past.restore("JF2 0 1\n1 0 4\n"));
    CHECK(past.game.units[4].hp>0 && past.game.units[4].morale==32 && !past.game.canRally(0));
    CHECK(!past.restore("JF2 0 1\n7 0 -1\n"));
    CHECK(past.game.rules==2);
    auto clear=s;clear.units[1].pos=clear.pos("A5");
    Game retreat(clear);
    CHECK(!retreat.surrounded(4));
    CHECK(retreat.apply({Op::attack,0,4}));
    CHECK(retreat.units[4].panic() && retreat.units[4].pos!=clear.pos("C3"));
    CHECK(retreat.retreats[1]==1 && retreat.prisoners[0]==0);
    auto shaken=s;shaken.units[0].morale=12;
    Game rallyGame(shaken);
    CHECK(!rallyGame.preview(0,4).hit);
    CHECK(rallyGame.apply({Op::rally,0}) && rallyGame.units[0].morale==47);
    CHECK(!rallyGame.apply({Op::rally,0}) && rallyGame.preview(0,4).hit);
    auto cut=s;cut.rounds=2;cut.supply=1;cut.leaders[0].trait=Trait::logistics;
    Game isolated(cut);
    CHECK(isolated.apply({Op::end})&&isolated.apply({Op::end}));
    CHECK(isolated.units[1].isolated==1 && isolated.units[1].morale==75);
    cut.leaders[0].trait=Trait::steady;
    Game normal(cut);
    CHECK(normal.apply({Op::end})&&normal.apply({Op::end}));
    CHECK(normal.units[1].morale==70);
    auto mentor=s;mentor.leaders[0].trait=Trait::mentor;
    Game fast(mentor);CHECK(fast.apply({Op::attack,0,4}) && fast.units[0].xp==8);
    Campaign campaign({trap,trap,trap});
    Session battle(campaign.current());
    CHECK(!campaign.advance(battle));
    CHECK(battle.play({Op::attack,0,4}));
    auto survivor=battle.game.units[0];
    CHECK(battle.play({Op::end})&&battle.play({Op::end}));
    CHECK(campaign.advance(battle));
    CHECK(battle.game.units.size()==5 && campaign.lost[1]==1);
    CHECK(battle.game.units[0].hp==survivor.hp && battle.game.units[0].xp==survivor.xp);
    CHECK(battle.game.sites[0].owner==-1);
    CHECK(battle.play({Op::hold,0}));
    auto saved=campaign.save(battle);
    Session resumed(s);
    std::istringstream in(saved);
    auto reconstructed=Campaign::load(in,resumed);
    CHECK(reconstructed->save(resumed)==saved);
    CHECK(reconstructed->prisoners==campaign.prisoners && reconstructed->lost==campaign.lost);
    auto truncated=std::istringstream(saved.substr(0,saved.size()-6));
    bool rejected=false;
    try{Campaign::load(truncated,resumed);}catch(const std::runtime_error&){rejected=true;}
    CHECK(rejected && reconstructed->save(resumed)==saved);
    CHECK(resumed.play({Op::end})&&resumed.play({Op::end}));
    CHECK(reconstructed->advance(resumed));
    CHECK(resumed.game.units.size()==5 && reconstructed->lost[1]==1);
    CHECK(reconstructed->finalStage() && !reconstructed->advance(resumed));
    for(auto& u:resumed.game.units)CHECK(u.core!=1 || u.side==0);
    // A combat elimination also persists, independent of surrender.
    string lethal=trap;lethal.replace(lethal.find("6 2 4 Vakt"),1,"15");
    Campaign elimination({lethal,lethal,lethal});
    Session hit(elimination.current());
    CHECK(hit.play({Op::attack,0,4}) && !hit.game.units[4].hp && !hit.game.prisoners[0]);
    CHECK(hit.play({Op::end})&&hit.play({Op::end})&&elimination.advance(hit));
    CHECK(hit.game.units.size()==5);
    auto tmp=fs::temp_directory_path()/("jarnfront-campaign-"+std::to_string(getpid()));
    CHECK(fs::create_directory(tmp));
    auto savePath=tmp/"parti.jf";
    vector<string> maps{readFile("scenarios/01-sund.front")};
    App app(maps,savePath);
    for(auto name:{"01-vadet","02-heden","03-hamn"})
        app.missions.push_back(readFile("campaign/"+string(name)+".front"));
    app.key('m');snap(app,"Meny03");app.click(770,211);
    CHECK(app.overlay==series);
    snap(app,"Befal03");app.click(351,342);CHECK(app.blue==1);
    app.action(chooseBlue);app.action(chooseBlue);app.action(beginSeries);
    CHECK(app.campaign && app.session.game.s->leaders[0].trait==Trait::steady);
    app.key('k');CHECK(app.session.game.units[0].morale==100);
    app.key('u');CHECK(app.session.game.units[0].morale==65);
    app.key('p');snap(app,"Stab03");app.key(27);
    for(int stage=0;stage<3;++stage){
        CHECK(int(app.campaign->completed.size())==stage);
        duel(app.session);
        app.selected=-1;
        app.action(save);
        auto state=app.campaign->save(app.session);
        app.start(0,false);CHECK(!app.campaign);
        app.action(load);CHECK(app.campaign && app.campaign->save(app.session)==state);
        auto& g=app.session.game;
        auto pts=app.campaign->standings(g);
        std::cout<<g.s->title<<" winner "<<g.winner<<" turns "<<g.turn
            <<" POW "<<g.prisoners[0]<<"/"<<g.prisoners[1]<<" campaign "<<pts[0]<<"/"<<pts[1]<<"\n";
        CHECK(pts[0]+pts[1]==(stage+1)*2+(stage==2?g.politicalBonus(0)+g.politicalBonus(1):0));
        app.action(staff);snap(app,"Rapport03_"+std::to_string(stage));
        if(stage<2)app.click(380,690);
    }
    app.start(0,false);
    app.key('m');app.action(mode);app.action(series);app.action(beginSeries);
    CHECK(app.session.humanBoth);
    duel(app.session);app.action(staff);app.action(advanceStage);
    CHECK(app.overlay==handover && app.session.humanBoth);
    fs::remove_all(tmp);
    std::cout<<"Morale, command, legacy, retreat, prisoners and campaign replay OK\n";
}
