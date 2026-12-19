#include "engine.hpp"
#include <algorithm>
#include <queue>
#include <sstream>
namespace front {
using std::find;
using std::min;
using std::max;
using std::to_string;
int Game::at(int p) const {
    for(int i=0;i<int(units.size());++i) if(units[i].hp && units[i].pos==p) return i;
    return -1;
}
bool Game::ready(int id) const {
    return winner<0 && id>=0 && id<int(units.size()) && units[id].hp &&
        !units[id].done && units[id].side==active;
}
int Game::zone(int p,int enemy) const {
    int count=0;
    for(auto& u:units) if(u.hp && u.side==enemy && s->distance(u.pos,p)==1) ++count;
    return count;
}
// A friendly garrison keeps a threatened supply corridor open.
vector<int> Game::supplyMap(int side) const {
    vector<int> d(s->cells.size(),-1);
    std::queue<int> q;
    int base=s->base[side],i=at(base);
    if(blocked(base) || resistance(base,side) || (i>=0 && units[i].side!=side)) return d;
    d[base]=0; q.push(base);
    while(!q.empty()){
        int p=q.front(); q.pop();
        if(d[p]>=s->supply) continue;
        for(int v:s->around(p)){
            if(d[v]>=0 || blocked(v) || resistance(v,side)) continue;
            int id=at(v);
            if(id<0 ? zone(v,1-side)>0 : units[id].side!=side) continue;
            d[v]=d[p]+1;
            q.push(v);
        }
    }
    return d;
}
vector<int> Paths::path(int p) const {
    vector<int> result;
    if(p<0 || p>=int(cost.size()) || cost[p]<0) return result;
    for(;p>=0;p=prev[p]) result.push_back(p);
    std::reverse(result.begin(),result.end());
    return result;
}
Paths Game::routes(int id) const {
    Paths r;
    r.cost.assign(s->cells.size(),-1); r.prev=r.cost;
    if(!ready(id) || units[id].moved) return r;
    auto& u=units[id];
    auto& t=s->types[u.type];
    int budget=rules>=3 && u.panic()?std::min(2,t.speed):t.speed;
    vector<bool> occupied(s->cells.size()),controlled(s->cells.size());
    for(size_t i=0;i<units.size();++i) if(intel[active].visible[i]){
        auto& seen=units[i];
        occupied[seen.pos]=true;
        if(seen.side!=active)for(int v:s->around(seen.pos))controlled[v]=true;
    }
    using Node=std::pair<int,int>;
    std::priority_queue<Node,vector<Node>,std::greater<Node>> q;
    q.emplace(0,u.pos); r.cost[u.pos]=0;
    while(!q.empty()){
        auto [cost,p]=q.top(); q.pop();
        if(cost!=r.cost[p] || (p!=u.pos && t.role!=Role::scout && controlled[p])) continue;
        for(int v:s->around(p)){
            int next=cost+s->cost(v,u.type);
            if(next>budget || blocked(v) || occupied[v] || (r.cost[v]!=-1 && r.cost[v]<=next)) continue;
            r.cost[v]=next; r.prev[v]=p; q.emplace(next,v);
        }
    }
    return r;
}
Damage Game::preview(int id,int opponent) const {
    if(!ready(id)||opponent<0||opponent>=int(units.size())) return {};
    if(!intel[active].visible[opponent])return {};
    auto& a=units[id]; auto& b=units[opponent];
    auto& t=s->types[a.type]; auto& d=s->types[b.type];
    int range=s->distance(a.pos,b.pos);
    if((rules>=3 && a.panic()) || !a.ammo || !b.hp || a.side==b.side || range>t.range ||
       (t.role==Role::gun && a.moved)) return {};
    if(fog && t.role!=Role::gun && !s->clearLine(a.pos,b.pos))return {};
    auto impact=[&](const Unit& u,const Type& type,int hp,const Unit& v,const Type& def){
        int flank=zone(v.pos,u.side)>=2;
        int cover=this->cover(v.pos)+(v.dug?2:0);
        if(type.role==Role::gun) cover/=2;
        int high=s->cells[u.pos]=='^';
        int close=type.role==Role::foot && s->cells[v.pos]=='T';
        int power=type.attack+(rules>=3?u.bonus():0)+flank+close+high-(10-hp)/3;
        return std::clamp(power-def.defense-cover,1,v.hp);
    };
    int hit=impact(a,t,a.hp,b,d),back=0;
    if((rules<3 || !b.panic()) && b.ammo && hit<b.hp && range<=d.range && d.role!=Role::gun &&
       (!fog || s->clearLine(b.pos,a.pos)))
        back=(impact(b,d,b.hp-hit,a,t)+1)/2;
    return {hit,back};
}
bool Game::canRescue(int id) const {
    return ready(id) && (rules<3 || !units[id].panic()) && (rules<4 || towns[units[id].pos].people>0) && find(villages.begin(),villages.end(),units[id].pos)!=villages.end();
}
void Game::capture(int id) {
    for(auto& m:sites) if(units[id].pos==m.pos && m.owner!=active){
        m.owner=active;
        report(s->side[active]+" tog "+m.name);
    }
}
void Game::finish(){
    if(active==1){
        if(rules>=4)civilRound();
        for(auto& m:sites) if(m.owner>=0 && !blocked(m.pos)) score[m.owner]+=m.points;
        if(turn>=s->rounds){
            timeLimit=true;
            winner=score[0]==score[1]?2:score[0]>score[1]?0:1;
            return;
        }
        ++turn;
    }
    active=1-active;
    auto net=supplyMap(active);
    for(auto& u:units) if(u.hp && u.side==active){
        u.watching=u.scanning=u.done=u.moved=false;
        if(net[u.pos]>=0){
            u.ammo=min(s->types[u.type].ammo,u.ammo+1);
            if(u.dug && !zone(u.pos,1-active)) u.hp=min(10,u.hp+2);
        }
    }
    if(rules>=3)regroup(net);
}
bool Game::apply(Order o){
    if(winner>=0)return false;
    if(o.op==Op::end){finish();survey();locked=true;return true;}
    if(!ready(o.id))return false;
    auto& u=units[o.id];
    string name=s->types[u.type].name+" "+s->coord(u.pos);
    if(o.op==Op::rally && canRally(o.id)){
        rallied=true;
        locked=false;
        u.morale=min(100,u.morale+rallyValue());
        report(s->leaders[active].name+" samlade "+s->coord(u.pos),active);
        return true;
    }
    if(o.op==Op::move){
        auto path=routes(o.id).path(o.target);
        if(path.size()<2)return false;
        locked=false;
        move(o.id,path);
        return true;
    }
    if(o.op==Op::attack){
        auto d=preview(o.id,o.target);
        if(!d.hit)return false;
        auto& b=units[o.target];
        locked=false;
        b.hp-=d.hit;u.hp-=d.counter;--u.ammo;
        if(d.counter)--b.ammo;
        u.dug=false;
        string result=" → "+s->coord(b.pos)+"  −"+to_string(d.hit)+" / −"+to_string(d.counter);
        report(name+result,active);
        if(fog)intel[1-active].messages.push_back(
            (intel[1-active].visible[o.id]?name:string("Okänd skytt"))+result);
        if(rules>=3){
            if(rules>=4)impactAt(b.pos,active);
            pressure(o.target,d.hit);
            if(d.counter)pressure(o.id,d.counter);
            promote(o.id,b.hp?2:3);
            if(d.counter)promote(o.target,1);
            checkDefeat();
        }else if(std::none_of(units.begin(),units.end(),[&](auto& v){return v.side!=active && v.hp;}))winner=active;
        else if(fog && !u.hp && std::none_of(units.begin(),units.end(),
                    [&](auto& v){return v.side==active && v.hp;}))winner=1-active;
    }else if(o.op==Op::rescue && canRescue(o.id)){
        villages.erase(find(villages.begin(),villages.end(),u.pos));
        score[active]+=s->rescue;
        if(rules>=4)dispatch(u.pos,active,true);
        report(s->coord(u.pos)+" evakuering   +"+to_string(s->rescue));
    }else if(canCivil(o)){
        civilOrder(o);
    }else if(o.op==Op::hold){
        if(rules>=3)u.morale=min(100,u.morale+8);
        u.dug=true;report(name+" tog skydd",active);
    }else if(o.op==Op::scan && canScan(o.id)){
        u.scanning=true;u.dug=false;report(name+" spanar",active);
    }else if(o.op==Op::ambush && canAmbush(o.id)){
        u.watching=true;u.dug=false;report(name+" i bakhåll",active);
    }else return false;
    u.done=true;
    if(o.op!=Op::attack)locked=o.op==Op::scan;
    survey();
    return true;
}
bool Session::play(Order o){
    if(!game.apply(o)) return false;
    history.push_back(o);
    return true;
}
bool Session::canUndo() const {
    return !game.locked && !history.empty() && history.back().op!=Op::end &&
           (humanBoth || game.active==0);
}
bool Session::undo(){
    if(!canUndo())return false;
    history.pop_back();
    Game next(*game.s,game.fog,game.rules);
    for(auto o:history) if(!next.apply(o)) return false;
    game=std::move(next); return true;
}
string Session::serialize() const {
    std::ostringstream out;
    out<<"JF"<<game.rules<<" "<<humanBoth<<" "<<history.size()<<"\n";
    for(auto o:history) out<<int(o.op)<<" "<<o.id<<" "<<o.target<<"\n";
    return out.str();
}
bool Session::restore(const string& data){
    std::istringstream in(data);
    string tag; int count; Session next(*game.s);
    if(!(in>>tag>>next.humanBoth>>count)||(tag!="JF1"&&tag!="JF2"&&tag!="JF3"&&tag!="JF4")||count<0||count>8000) return false;
    if(tag!="JF4")next.game=Game(*game.s,tag!="JF1",tag[2]-'0');
    for(int n=0;n<count;++n){
        int op,id,target;
        if(!(in>>op>>id>>target)||op<0||op>int(next.game.rules>=4?Op::shelter:next.game.rules==3?Op::rally:next.game.fog?Op::ambush:Op::end)||!next.play({Op(op),id,target})) return false;
    }
    if(in>>tag) return false;
    *this=std::move(next); return true;
}
}
