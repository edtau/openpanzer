#pragma once
#include "campaign.hpp"
#include "platform.hpp"
#include <filesystem>
#include <cmath>
namespace front {
constexpr int W=1320,H=840;
struct Point {double x,y;};
struct Board {
    double r,dx,dy;
    const Scenario& s;
    explicit Board(const Scenario& data):s(data){
        r=std::min(885./(1.73205*(s.width+.5)),610./(s.height*1.5+.5));
        dx=487-1.73205*r*(s.width-.5)/2;
        dy=435-.75*r*(s.height-1);
    }
    Point center(int p) const {
        return {dx+1.73205*r*(p%s.width+.5*((p/s.width)%2)),dy+1.5*r*(p/s.width)};
    }
    int cell(int x,int y) const {
        for(int p=0;p<int(s.cells.size());++p){
            auto a=center(p);
            double u=std::abs(a.x-x),v=std::abs(a.y-y);
            if(u<=r*.8660254 && u+1.73205*v<=r*1.73205) return p;
        }
        return -1;
    }
};
enum Button { end=1,hold,rescue,next,undo,save,load,menu,help,supply,back,mode,editor,scan,ambush,vision,handover,fieldGuide,moraleGuide,staff,rally,series,chooseBlue,chooseRed,beginSeries,advanceStage,priorPage,nextPage,exportDraft,swapTeam,cycle,civilians,refugees,scenario=100,tool=200,relief=300 };
struct Hit {
    double x,y,w,h; int action;
    bool contains(int a,int b)const{return a>=x && a<x+w && b>=y && b<y+h;}
};
struct App {
    vector<Scenario> maps;
    vector<string> raw;
    int index=0,selected=-1,hover=-1,mx=-1,my=-1,overlay=0,flash=-1;
    bool showVision=false,showSupply=false,chooseBoth=false;
    string notice;
    vector<Hit> buttons;
    std::filesystem::path savePath;
    vector<string> missions;
    std::unique_ptr<Campaign> campaign;
    int blue=0,red=1,page=0;
    Session session;
    Commander leader(int side) const;
    void startCampaign();
    void continueCampaign();
    Scenario draft;
    vector<Scenario> edits;
    int brush=0,kind=0,team=0,custom=-1;
    void paint(int);
    void exportMap();
    App(const App&)=delete;
    App& operator=(const App&)=delete;
    explicit App(vector<string> data,std::filesystem::path path);
    void start(int map,bool both);
    bool ai() const;
    int viewer() const { return session.humanBoth?session.game.active:0; }
    void selectNext();
    void play(Order);
    void action(int);
    void click(int,int);
    void key(int);
    void step();
    void draw(cairo_t*);
};
}
