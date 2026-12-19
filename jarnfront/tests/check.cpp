#include "view.hpp"
#include <iostream>
#include <sstream>
#include <fstream>
#include <algorithm>
#include <unistd.h>
#include <stdexcept>
using namespace front;
namespace fs=std::filesystem;
static int checks=0;
#define EXPECT(expr) do{ ++checks; if(!(expr))throw std::runtime_error(std::to_string(__LINE__)+" " #expr); }while(false)
int main(){
    vector<string> data;
    for(string name:{"01-sund","02-pass","03-hed"}){
        std::ifstream input("scenarios/"+name+".front");
        data.emplace_back(std::istreambuf_iterator<char>(input),std::istreambuf_iterator<char>());
        std::istringstream f(data.back());
        auto m=Scenario::read(f);
        std::istringstream saved(m.write());
        EXPECT(Scenario::read(saved).write()==m.write());
        Board board(m);
        for(int p=0;p<int(m.cells.size());++p){
            auto a=board.center(p);
            EXPECT(board.cell(a.x,a.y)==p);
            for(auto q:m.around(p)){
                EXPECT(m.distance(p,q)==1);
                EXPECT(m.distance(q,p)==1);
            }
        }
        for(int swap=0;swap<2;++swap){
            if(swap){
                for(auto& u:m.units)u.side^=1;
                for(auto& site:m.sites) if(site.owner>=0)site.owner^=1;
                std::swap(m.base[0],m.base[1]); std::swap(m.side[0],m.side[1]);
            }
            Session session(m); auto& g=session.game;
            while(g.winner<0){
                auto o=g.think();
                EXPECT(session.play(o));
                EXPECT(session.history.size()<500);
                for(auto& u:g.units){
                    EXPECT(u.hp>=0 && u.hp<=10 && u.ammo>=0 && u.ammo<=m.types[u.type].ammo);
                    EXPECT(m.cells[u.pos]!='~');
                }
            }
            Session restored(m); EXPECT(restored.restore(session.serialize()));
            EXPECT(restored.game.log==g.log && restored.game.winner==g.winner && restored.game.score==g.score);
            EXPECT(!restored.play({Op::end}));
            EXPECT(!restored.restore("JF1 0 2\n0 0 999\n"));
            EXPECT(restored.serialize()==session.serialize());
            std::cout<<m.title<<" | "<<m.side[0]<<" first | "<<g.score[0]<<" - "<<g.score[1]
                     <<" | "<<(g.winner==2?"draw":m.side[g.winner])<<(g.timeLimit?" points":" elimination")<<"\n";
        }
    }
    auto invalid=[&](string bad){
        std::istringstream in(bad);
        try{Scenario::read(in);return false;}catch(std::runtime_error&){return true;}
    };
    EXPECT(invalid(""));
    EXPECT(invalid(data[0]+"unit 0 p B2\n"));
    EXPECT(invalid(data[0]+"site F1 1 Water\n"));
    EXPECT(invalid(data[0]+"unit 1 z B3\n"));
    EXPECT(invalid(data[0]+"unit 1 i A99\n"));
    EXPECT(invalid(data[0]+"bad\n"));
    EXPECT(invalid("map 25 4\n"));
    std::istringstream input(data[0]);auto s=Scenario::read(input);
    auto p=[&](string v){return s.pos(v);};
    Session session(s); auto& g=session.game;
    EXPECT(!g.apply({Op::move,0,-1}));
    EXPECT(!g.apply({Op::move,0,p("B2")}));
    EXPECT(!g.apply({Op::attack,0,1}));
    EXPECT(!g.apply({Op::attack,0,5}));
    EXPECT(!g.apply({Op::hold,7}));
    EXPECT(g.routes(0).cost[p("F3")]==3);
    EXPECT(g.routes(0).path(p("F3")).size()==4);
    EXPECT(session.play({Op::move,0,p("F3")}));
    EXPECT(g.sites[0].owner==0);
    EXPECT(!session.play({Op::move,0,p("G3")}));
    EXPECT(session.undo() && g.sites[0].owner==-1);
    EXPECT(session.play({Op::move,3,p("F5")}));
    EXPECT(session.play({Op::rescue,3}));
    EXPECT(g.score[0]==4 && !g.canRescue(3));
    EXPECT(session.undo() && g.canRescue(3) && g.score[0]==0);
    EXPECT(session.play({Op::end})&&!session.undo());
    Game fight(s);
    fight.units[5].pos=p("D3");
    auto hit=fight.preview(0,5);
    EXPECT(hit.hit>0 && hit.counter>0);
    EXPECT(fight.apply({Op::attack,0,5}));
    EXPECT(fight.units[5].hp==10-hit.hit && fight.units[0].hp==10-hit.counter);
    EXPECT(!fight.apply({Op::attack,0,5}));
    fight.units[2].moved=true;
    EXPECT(!fight.preview(2,5).hit);
    fight.units[2].moved=false;
    EXPECT(fight.preview(2,5).hit);
    fight.units[2].ammo=0;
    EXPECT(!fight.preview(2,5).hit);
    fight.units[5].pos=s.base[0];
    EXPECT(fight.supplyMap(0)[p("B4")]==-1);
    Game rest(s);rest.units[1].hp=6; rest.units[1].ammo=1;
    EXPECT(rest.apply({Op::hold,1}) && rest.apply({Op::end}) && rest.apply({Op::end}));
    EXPECT(rest.units[1].hp==8 && rest.units[1].ammo==2);
    Game timed(s);
    for(int i=0;i<2*s.rounds;i++)EXPECT(timed.apply({Op::end}));
    EXPECT(timed.winner==2 && timed.timeLimit);
    auto tmp=fs::temp_directory_path()/("jarnfront-test-"+std::to_string(getpid()));
    EXPECT(fs::create_directory(tmp));
    auto file=tmp/"parti.jf";
    auto surface=cairo_image_surface_create(CAIRO_FORMAT_ARGB32,W,H);
    auto c=cairo_create(surface);
    auto draw=[&](App& app,string name){
        app.draw(c);
        if(getenv("PREVIEWS"))EXPECT(!cairo_surface_write_to_png(surface,("../"+name+".png").c_str()));
    };
    App app(data,file);
    draw(app,"Jarnfront");
    app.click(467,335);
    EXPECT(app.session.game.units[0].pos==p("F3"));
    app.action(save);app.key('u');EXPECT(app.session.game.units[0].pos==p("C3"));
    App other(data,file);other.key(SDLK_F9);
    EXPECT(other.session.game.units[0].pos==p("F3"));
    app.action(help);draw(app,"Guide");app.key(27);
    app.key('m');draw(app,"Menu");app.click(302,669);EXPECT(app.overlay==editor);
    app.action(tool+1);app.click(82,202);EXPECT(app.draft.cells[0]=='F');
    app.action(tool+2);app.click(82,202);EXPECT(app.draft.cells[0]=='^');
    app.action(undo);EXPECT(app.draft.cells[0]=='F');
    app.action(tool+8);app.paint(p("D4"));
    app.action(tool+9);app.paint(p("D5"));
    app.action(tool+11);app.paint(p("C4"));draw(app,"Kartverkstad");
    app.action(exportDraft);
    EXPECT(app.index==3 && app.session.game.units.size()==11 && app.session.game.sites.size()==3);
    app.action(save);
    app.action(menu);app.action(editor);app.action(tool+7);app.paint(p("C4"));app.action(exportDraft);
    EXPECT(app.session.game.units.size()==10);
    App fresh(data,file);
    fresh.action(load);EXPECT(fresh.session.game.units.size()==11);
    fresh.action(menu);fresh.action(mode);fresh.action(scenario+1);
    fresh.action(end);EXPECT(!fresh.ai() && fresh.session.game.active==1);
    draw(fresh,"Pass");
    cairo_destroy(c);cairo_surface_destroy(surface);
    fs::remove_all(tmp);
    std::cout<<"OK  "<<checks<<" assertions\n";
}
