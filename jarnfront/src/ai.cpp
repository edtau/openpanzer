#include "engine.hpp"
#include <algorithm>
#include <queue>

namespace front {
// Reverse shortest-path field. Long-term plans ignore traffic, actual orders
// always use the same occupancy and control rules as a human player.
static vector<int> field(const Game& g,const Unit& u){
    const Scenario& s=*g.s;
    using Node=std::pair<int,int>;
    std::priority_queue<Node,vector<Node>,std::greater<Node>> q;
    vector<int> d(s.cells.size(),10000);
    auto seed=[&](int p,int weight){
        if(weight<d[p]) {d[p]=weight;q.emplace(weight,p);}
    };
    for(auto& obj:g.sites) if(obj.owner!=u.side) seed(obj.pos,-obj.points);
    if(s.rescue>0) for(int p:g.villages) seed(p,-std::min(5,s.rescue/2));
    if(!u.ammo) seed(s.base[u.side],-4);
    if(q.empty()) for(auto& enemy:g.units) if(enemy.hp && enemy.side!=u.side) seed(enemy.pos,0);
    if(q.empty()) for(auto& c:g.intel[u.side].last) if(c.pos>=0)seed(c.pos,1);
    if(q.empty()) seed(s.base[1-u.side],0);
    while(!q.empty()){
        auto [cost,p]=q.top(); q.pop();
        if(cost!=d[p]) continue;
        for(int v:s.around(p)) if(!g.blocked(v) && !g.blocked(p)) seed(v,cost+s.cost(p,u.type));
    }
    return d;
}
Order Game::think() const {
    return observed(active).plan();
}
Order Game::plan() const {
    // Re-evaluate the board after every action, including a move.
    int weak=-1;
    for(int i=0;i<int(units.size());++i) if(canRally(i) && units[i].morale<55 &&
        (weak<0 || units[i].morale<units[weak].morale))weak=i;
    if(weak>=0)return {Op::rally,weak};
    int id=-1,priority=-1;
    for(int i=0;i<int(units.size());++i) if(ready(i)){
        auto& u=units[i];
        int value=u.moved?100:canRescue(i)?90:s->types[u.type].role==Role::gun?20:10;
        // Find contacts before deciding whether the guns need to redeploy.
        if(fog && value==10 && s->types[u.type].role==Role::scout)value=25;
        if(value>priority){id=i; priority=value;}
    }
    if(id<0) return {Op::end};
    auto& u=units[id];
    auto& type=s->types[u.type];
    if(rules>=3 && u.panic())return {Op::hold,id};
    auto routesHere=routes(id);
    auto dist=field(*this,u);
    auto net=supplyMap(active);
    int best=-100000;
    Order choice{Op::hold,id};
    Game trial=*this;
    for(int p=0;p<int(s->cells.size());++p){
        if(p!=u.pos && routesHere.cost[p]<=0) continue;
        auto& mover=trial.units[id];
        mover=u;
        mover.pos=p;
        if(p!=u.pos){mover.moved=true; mover.dug=false;}
        int danger=zone(p,1-active);
        int value=-dist[p]*6+cover(p)*2-danger*(u.hp<=4?9:2);
        if(net[p]>=0) value+=u.ammo?2:24;
        if(p==u.pos) value+=2;
        if(type.role==Role::gun) value-=danger*16;
        if(rules>=3 && (u.morale<45 || u.hp<=3)){
            value-=danger*17;
            if(net[p]>=0)value+=14;
            if(!danger && p==u.pos)value+=10;
        }
        for(auto& m:sites) if(m.pos==p)
            value+=(m.owner!=active?35:danger?16:2)*m.points;
        Order action{Op::hold,id};
        int reward=0;
        if(trial.canRescue(id) && s->rescue){
            action={Op::rescue,id}; reward=30+s->rescue*9;
        }
        if(rules>=4 && stock[active]){
            auto consider=[&](Op op,int target,int urgency){
                Order order{op,id,target};
                if(urgency>reward && trial.canCivil(order)){reward=urgency;action=order;}
            };
            auto near=s->around(p);near.push_back(p);
            for(int v:near){
                auto& town=towns[v];
                consider(Op::repair,v,blocked(v)?45:town.damage*12);
                consider(Op::aid,v,resistance(v,active)?35:(!town.water||!town.food)?27:town.patients?20:std::min(town.water,town.food)==1?12:0);
                consider(Op::treat,v,(10-u.hp)*5);
                consider(Op::shelter,v,30);
            }
        }
        for(int j=0;j<int(units.size());++j){
            auto hit=trial.preview(id,j);
            if(!hit.hit) continue;
            int benefit=hit.hit*7-hit.counter*5+(hit.hit==units[j].hp?32:0);
            for(auto& m:sites) if(m.pos==units[j].pos) benefit+=8*m.points;
            if(rules>=4 && towns[units[j].pos].people>0)benefit-=14;
            if(benefit>reward){reward=benefit; action={Op::attack,id,j};}
        }
        if(!reward && p==u.pos){
            if(canScan(id) && !danger)action={Op::scan,id};
            else if(canAmbush(id))action={Op::ambush,id};
        }
        // Preserve damaged campaign units when a supplied fallback is available.
        if(rules>=3 && u.core && u.hp<=5 && turn<s->rounds && !canRescue(id)){
            value=-s->distance(p,s->base[active])*2-50*danger+cover(p)*5;
            if(net[p]>=0)value+=35;
            if(!danger && net[p]>=0 && p==u.pos)value+=15;
            if(!danger && !trial.canRescue(id) && action.op!=Op::treat)action={Op::hold,id};
            reward=reward/3;
        }
        if(value+reward>best){
            best=value+reward;
            choice=p==u.pos?action:Order{Op::move,id,p};
        }
    }
    return choice;
}
}
