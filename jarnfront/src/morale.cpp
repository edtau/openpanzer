#include "engine.hpp"
#include <algorithm>
namespace front {
using std::to_string;
string Commander::ability() const {
    if(trait==Trait::steady)return "Samlar +35 moral";
    if(trait==Trait::mentor)return "Extra erfarenhet i strid";
    return "Halverad isoleringsförlust";
}
string Unit::state() const {
    if(captured)return "Tillfångataget";
    if(!hp)return "Utslaget";
    if(panic())return "Panik";
    if(morale<45)return "Skakat";
    return veteran()?"Veteran":"Stridsklart";
}
bool Game::canRally(int id) const {
    return rules>=3 && !rallied && ready(id) && units[id].morale<100;
}
int Game::rallyValue() const {
    return s->leaders[active].trait==Trait::steady?35:25;
}
void Game::promote(int id,int points){
    auto& u=units[id];
    if(rules<3 || !u.hp)return;
    bool old=u.veteran();
    u.xp=std::min(99,u.xp+points+(s->leaders[u.side].trait==Trait::mentor));
    if(!old && u.veteran())report(s->coord(u.pos)+" nådde veteranstatus",u.side);
}
// Retreats use the true board only at resolution. Neither AI planning nor
// attack previews query unseen enemy locations to predict a safe exit.
int Game::retreatRoute(int id) const {
    auto& u=units.at(id);
    int target=-1,best=-10000;
    for(int p:s->around(u.pos)){
        if(s->cells[p]=='~' || at(p)>=0 || zone(p,1-u.side))continue;
        int value=3*s->cover(p)-4*s->distance(p,s->base[u.side])+zone(p,u.side);
        if(value>best){best=value;target=p;}
    }
    return target;
}
bool Game::surrounded(int id) const {
    auto& u=units.at(id);
    return u.hp && zone(u.pos,1-u.side) && retreatRoute(id)<0;
}
void Game::pressure(int id,int damage,bool surprise){
    auto& u=units[id];
    if(rules<3 || !u.hp)return;
    int nearby=zone(u.pos,1-u.side);
    int shock=damage*9+(surprise?10:0)+(nearby>=2?8:0);
    if(u.veteran())shock=std::max(0,shock-4);
    u.morale=std::max(0,u.morale-shock);
    if(!u.panic())return;
    int origin=u.pos;
    bool seen=intel[1-u.side].visible[id];
    u.dug=u.watching=u.scanning=false;
    u.done=true;
    int p=retreatRoute(id);
    if(p>=0){
        u.pos=p;
        ++retreats[u.side];
        report("Panik • "+s->coord(origin)+" → "+s->coord(p),u.side);
        if(seen)intel[1-u.side].messages.push_back("Reträtt från "+s->coord(origin));
    }else if(nearby){
        u.captured=u.hp;
        prisoners[1-u.side]+=u.hp;
        u.hp=0;
        report("Kapitulation "+s->coord(origin)+" • "+to_string(u.captured)+" i fångenskap");
    }else report("Panik vid "+s->coord(origin),u.side);
    locked=true;
}
void Game::checkDefeat(){
    bool present[2]={};
    for(auto& u:units)if(u.hp)present[u.side]=true;
    if(!present[0] || !present[1])winner=present[0]?0:present[1]?1:2;
}
void Game::regroup(const vector<int>& net){
    rallied=false;
    for(int i=0;i<int(units.size());++i){
        auto& u=units[i];
        if(!u.hp || u.side!=active)continue;
        bool linked=net[u.pos]>=0;
        if(linked){
            if(u.isolated)report("Kontakt återställd "+s->coord(u.pos),active);
            u.isolated=0;
            int gain=zone(u.pos,1-active)?2:9;
            u.morale=std::min(100,u.morale+gain+(u.dug?8:0));
        }else{
            ++u.isolated;
            if(u.isolated==1)report("Isolerat vid "+s->coord(u.pos),active);
            int loss=std::min(20,6+u.isolated*4);
            if(s->leaders[active].trait==Trait::logistics)loss/=2;
            if(u.dug)loss=std::max(1,loss-4);
            bool wasPanicked=u.panic();
            u.morale=std::max(0,u.morale-loss);
            if(u.panic()){
                if(zone(u.pos,1-active))pressure(i,0);
                else if(!wasPanicked)report("Panik vid "+s->coord(u.pos),active);
            }
        }
    }
    checkDefeat();
}
}
