#include "engine.hpp"
#include <algorithm>
#include <queue>

namespace front {
using std::max;
using std::min;
using std::to_string;

void Game::initCivil(){
    civil=s->inherited;
    // Earlier damage ties up the reconstruction service for one stage.
    int reserve=max(2,5-civil.repairsDue);
    stock={reserve,reserve};
    towns.resize(s->cells.size());
    for(int p=0;p<int(towns.size());++p)if(s->cells[p]=='T'){
        auto& t=towns[p];
        t.people=600;t.food=t.water=3;
        t.hospital=min(s->distance(p,s->base[0]),s->distance(p,s->base[1]))<=2;
    }
    for(int p:villages){
        auto& t=towns[p];
        t.people=200;t.food=t.water=2;t.hospital=false;
    }
    for(auto& d:s->districts){
        auto& t=towns[d.pos];
        t.people=d.residents;t.food=d.food;t.water=d.water;t.hospital=d.hospital;
    }
    for(auto& t:towns)for(int a:{0,1})
        t.trust[a]=50+std::clamp(civil.reputation[a],-25,25);
}
bool Game::blocked(int p) const {
    return s->cells[p]=='~' || (rules>=4 && s->cells[p]=='=' && towns[p].damage==2);
}
bool Game::resistance(int p,int side) const {
    return rules>=4 && towns[p].people>0 && towns[p].trust[side]<=25;
}
int Game::cover(int p) const {
    return max(0,s->cover(p)-(rules>=4 && s->cells[p]=='T'?towns[p].damage:0));
}
int Game::travelling() const {
    int total=0;
    for(auto& c:columns)total+=c.people;
    return total;
}
CivilRecord Game::legacy() const {
    CivilRecord result=civil;
    for(auto& c:columns)result.camps[c.destination]+=c.people;
    result.repairsDue=0;
    for(auto& t:towns)result.repairsDue+=t.damage;
    return result;
}
int Game::politicalBonus(int a) const {
    return rules>=4 && civil.reputation[a]-civil.reputation[1-a]>=10 ? 3 : 0;
}
static void adjust(Town& t,int a,int amount){
    t.trust[a]=std::clamp(t.trust[a]+amount,0,100);
}
void Game::dispatch(int p,int side,bool escorted){
    auto& t=towns[p];
    // Patients remain in their community until an organised evacuation.
    int count=escorted?t.people:min(t.people-t.patients,max(1,t.people/4));
    if(count<=0)return;
    columns.push_back({p,count,side,escorted});
    t.people-=count;
    if(escorted)t.patients=0;
    if(!t.people)villages.erase(std::remove(villages.begin(),villages.end(),p),villages.end());
    if(!escorted)report(to_string(count)+" på flykt från "+s->coord(p));
}
void Game::impactAt(int p,int attacker){
    auto& t=towns[p];
    if(t.people<0 && s->cells[p]!='=')return;
    if(t.damage<2){
        ++t.damage;
        report(s->coord(p)+(t.damage==2?" förstörd":" skadad"));
        civil.reputation[attacker]-=t.people>0?5:2;
    }else if(t.people>0) --civil.reputation[attacker];
    if(t.people<=0)return;
    adjust(t,attacker,-25);
    t.patients+=min(t.people-t.patients,max(1,t.people/10));
    t.water=max(0,t.water-1);
    dispatch(p,s->distance(p,s->base[1])<s->distance(p,s->base[0]),false);
    if(resistance(p,attacker))report("Partisaner stoppar underhåll vid "+s->coord(p),attacker);
}

bool Game::canCivil(Order o) const {
    if(rules<4 || !ready(o.id) || units[o.id].panic() || stock[active]<=0 ||
       o.target<0 || o.target>=int(towns.size()) ||
       s->distance(units[o.id].pos,o.target)>1)return false;
    auto& t=towns[o.target];
    switch(o.op){
    case Op::aid:return t.people>0 && (t.food<=2 || t.water<=2 || t.patients>0);
    case Op::repair:return t.damage>0;
    case Op::treat:return t.hospital && t.damage<2 && t.water>0 && units[o.id].hp<10;
    case Op::shelter:return o.target==s->base[active] && civil.camps[active]>0;
    default:return false;
    }
}
void Game::civilOrder(Order o){
    auto& t=towns[o.target];
    --stock[active];
    string msg=s->coord(o.target)+"  ";
    if(o.op==Op::repair){
        --t.damage;
        adjust(t,active,15);
        civil.reputation[active]+=2;
        msg+="återuppbyggnad";
    }else if(o.op==Op::aid){
        t.food=min(6,t.food+3);t.water=min(6,t.water+3);
        t.patients=max(0,t.patients-25);
        adjust(t,active,20);
        civil.reputation[active]+=2;
        msg+="nödhjälp";
    }else if(o.op==Op::treat){
        auto& u=units[o.id];
        u.hp=min(10,u.hp+3);
        --t.water;
        msg+="sjukvård";
    }else{
        int people=min(250,civil.camps[active]);
        civil.camps[active]-=people;
        civil.sheltered+=people;
        civil.reputation[active]+=3;
        msg+=to_string(people)+" fick bostad";
    }
    report(msg);
}

// Reverse BFS uses public infrastructure only. Military fog must not
// reveal a hidden unit through a convoy's route or a disabled button.
static vector<int> homeward(const Game& g,int side){
    vector<int> next(g.towns.size(),-1);
    int base=g.s->base[side];
    if(g.blocked(base))return next;
    std::queue<int> open;
    open.push(base);next[base]=base;
    while(!open.empty()){
        int p=open.front();open.pop();
        for(int v:g.s->around(p))if(next[v]<0 && !g.blocked(v)){
            next[v]=p;open.push(v);
        }
    }
    return next;
}
void Game::civilRound(){
    for(int p=0;p<int(towns.size());++p){
        auto& t=towns[p];
        if(t.people<=0)continue;
        // Working farms and waterworks provide partial replenishment.
        if(t.damage || turn%2)t.food=max(0,t.food-1);
        if(t.damage || turn%3)t.water=max(0,t.water-1);
        if(!t.water || !t.food){
            for(int a:{0,1})adjust(t,a,-5);
            dispatch(p,s->distance(p,s->base[1])<s->distance(p,s->base[0]),false);
        }else if(t.hospital && t.damage<2)t.patients=max(0,t.patients-40);
    }
    if(columns.empty())return;
    for(int a:{0,1}){
        auto next=homeward(*this,a);
        for(auto& c:columns)if(c.destination==a){
            for(int n=0;n<2 && next[c.pos]>=0;++n)c.pos=next[c.pos];
            if(c.pos==s->base[a] && !blocked(c.pos)){
                report(to_string(c.people)+" i säkerhet vid "+s->coord(c.pos));
                civil.sheltered+=c.people;
                if(c.escorted)civil.reputation[a]+=4;
                c.people=0;
            }
        }
    }
    columns.erase(std::remove_if(columns.begin(),columns.end(),
                  [](auto& c){return !c.people;}),columns.end());
}
}
