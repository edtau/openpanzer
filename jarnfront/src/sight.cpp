#include "engine.hpp"
#include <algorithm>
#include <cmath>

namespace front {
// Interpolate between hex centers in cube coordinates, correcting the
// largest rounding error. A fixed tie-break makes the line reversible.
bool Scenario::clearLine(int a,int b) const {
    int n=distance(a,b);
    auto axial=[this](int p){return p%width-p/width/2;};
    for(int k=1;k<n;++k){
        double x=double((n-k)*axial(a)+k*axial(b))/n+1e-6;
        double z=double((n-k)*(a/width)+k*(b/width))/n+2e-6;
        double y=-x-z;
        int q=std::round(x),r=std::round(z),v=std::round(y);
        double dx=std::abs(q-x),dy=std::abs(v-y),dz=std::abs(r-z);
        if(dx>dy && dx>dz)q=-v-r;
        else if(dz>dy)r=-q-v;
        int col=q+r/2;
        if(r<0||r>=height||col<0||col>=width)return false;
        char t=cells[r*width+col];
        if(t=='F'||t=='^'||t=='T')return false;
    }
    return true;
}
int Game::sight(const Unit& u) const {
    int radius=s->types[u.type].role==Role::scout?4:2;
    return radius+(s->cells[u.pos]=='^')+2*u.scanning;
}
bool Game::canScan(int id) const {
    return fog && ready(id) && (rules<3 || !units[id].panic()) && s->types[units[id].type].role==Role::scout;
}
bool Game::canAmbush(int id) const {
    if(!fog || !ready(id))return false;
    auto& u=units[id];
    auto role=s->types[u.type].role;
    return (rules<3 || !u.panic()) && (role==Role::foot || role==Role::scout) && u.ammo>0 &&
           cover(u.pos)>=2 && !zone(u.pos,1-active);
}
Game::Game(const Scenario& data,bool limited,int version):s(&data),units(data.units),
    sites(data.sites),villages(data.villages),fog(limited),rules(limited?version:1){
    if(rules>=4)initCivil();
    for(auto& u:units)if(!fog || u.side==active)u.watching=false;
    survey();
    locked=false;
}
void Game::survey(){
    for(int team:{0,1}){
        auto& info=intel[team];
        auto prev=info.visible;
        auto oldLight=info.light;
        info.light.assign(s->cells.size(),fog?0:2);
        info.visible.assign(units.size(),0);
        info.last.resize(units.size());
        for(auto& u:units) if(fog && u.side==team && u.hp){
            int limit=sight(u);
            bool scout=s->types[u.type].role==Role::scout;
            for(int p=0;p<int(s->cells.size());++p){
                if(info.light[p]==2)continue;
                int d=s->distance(u.pos,p);
                if(d>limit || !s->clearLine(u.pos,p))continue;
                // Strong observation also reveals units lying in ambush.
                info.light[p]=(d<=1 || (scout && (u.scanning || d<=2)))?2:1;
            }
        }
        if(team==active && !oldLight.empty()){
            for(size_t p=0;p<oldLight.size();++p)
                if(info.light[p]>oldLight[p])locked=true;
        }
        for(size_t i=0;i<units.size();++i){
            auto& u=units[i];
            bool friendly=u.side==team;
            info.visible[i]=u.hp && (friendly || info.light[u.pos]>(u.watching?1:0));
            if(friendly)continue;
            auto& mark=info.last[i];
            if(info.visible[i]){
                if(team==active && !prev.empty() && !prev[i])locked=true;
                mark={u.pos,u.type,turn};
            }else if(mark.pos>=0 && (info.light[mark.pos] || turn-mark.turn>2)){
                mark=Contact{};
            }
        }
    }
}
// Make hidden pieces inert before pathfinding, AI scoring, supply previews
// or rendering. Preserve indices so a planned order maps to the real game.
Game Game::observed(int viewer) const {
    Game copy=*this;
    copy.log=intel[viewer].messages;
    copy.intel[1-viewer]=Intel{};
    for(size_t i=0;i<units.size();++i){
        if(!intel[viewer].visible[i])copy.units[i]={1-viewer,0,-1,0,0};
    }
    return copy;
}
void Game::report(const string& event,int audience){
    log.push_back(event);
    for(int side:{0,1})if(!fog||audience<0||audience==side)
        intel[side].messages.push_back(event);
}
void Game::move(int id,const vector<int>& path){
    auto& u=units[id];
    string start=s->coord(u.pos);
    u.moved=true;
    u.dug=false;
    bool scout=s->types[u.type].role==Role::scout;
    if(!fog)u.pos=path.back();
    else for(size_t step=1;step<path.size();++step){
        int p=path[step];
        if(at(p)>=0){locked=true;break;}
        u.pos=p;
        int trigger=-1;
        for(int i=0;i<int(units.size());++i){
            auto& enemy=units[i];
            if(enemy.side!=active && enemy.hp && enemy.watching && enemy.ammo &&
               !intel[active].visible[i] && s->distance(p,enemy.pos)==1){
                trigger=i;break;
            }
        }
        survey();
        if(trigger>=0){
            auto& enemy=units[trigger];
            enemy.watching=false;
            --enemy.ammo;
            int loss=std::clamp(s->types[enemy.type].attack-s->types[u.type].defense
                                -cover(p),1,4);
            loss=std::min(loss,u.hp);
            u.hp-=loss;u.done=true;locked=true;
            report("Bakhåll "+s->coord(enemy.pos)+" → "+s->coord(p)+"   −"+std::to_string(loss));
            if(rules>=3){
                if(rules>=4)impactAt(p,enemy.side);
                pressure(id,loss,true);
                promote(trigger,2);
                checkDefeat();
                survey();
            }else if(!u.hp){
                if(std::none_of(units.begin(),units.end(),[&](auto& a){return a.side==active&&a.hp;}))
                    winner=1-active;
                survey();
            }
            break;
        }
        if(!scout && zone(p,1-active))break;
    }
    if(!fog)survey();
    report(s->types[u.type].name+" "+start+" → "+s->coord(u.pos),active);
    if(fog && intel[1-active].visible[id])
        intel[1-active].messages.push_back("Fiende vid "+s->coord(u.pos));
    if(u.hp && !(rules>=3 && u.panic()))capture(id);
}
}
