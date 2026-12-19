#include "engine.hpp"
#include <iostream>
#include <fstream>
#include <algorithm>
#include <set>
using namespace front;
struct Result { int winner,round,diff;bool timed; int retreats,prisoners; };
Result run(Scenario s,bool swap){
    if(swap){
        std::swap(s.base[0],s.base[1]);
        std::swap(s.leaders[0],s.leaders[1]);
        for(auto& u:s.units)u.side^=1;
        for(auto& m:s.sites)if(m.owner>=0)m.owner^=1;
    }
    Game g(s);
    while(g.winner<0)if(!g.apply(g.think()))throw std::runtime_error("Illegal AI order");
    return {g.winner==2?2:g.winner^int(swap),g.turn,std::abs(g.score[0]-g.score[1]),g.timeLimit,g.retreats[0]+g.retreats[1],g.prisoners[0]+g.prisoners[1]};
}
int main(int argc,char** argv){
    if(argc!=2)return 1;
    std::ifstream in(argv[1]);auto s=Scenario::read(in);
    vector<vector<string>> groups;
    vector<int> ids;
    if(s.title=="Sundets broar"){
        ids={2,7,3,8};
        groups={{"B4","A4","C4","B5","C5"},{"I5","J5","J4","J3","K5"},{"C6","B6","D6"},{"I3","H3","J3"}};
    }else if(s.title=="Gränspasset"){
        ids={2,9,3,10};
        groups={{"D5","E5","E4","D4"},{"K3","I2","J4","J2"},{"B6","C6","D6"},{"J7","K7","J6"}};
    }else if(s.title=="Slaget vid Rönnhed"){
        ids={2,7,4,5};
        groups={{"B4","C4","B5","B3"},{"H4","G4","H3","H5"},{"B6","C6","B7"},{"H2","G2","H1"}};
    }else return 1;
    std::cout<<"position1,position2,position3,position4,first0_winner,first1_winner,round0,round1,gap0,gap1,points0,points1,retreats0,retreats1,captured0,captured1\n";
    for(auto a:groups[0])for(auto b:groups[1])for(auto c:groups[2])for(auto d:groups[3]){
        int i=0;
        for(auto p:{a,b,c,d}) s.units.at(ids[i++]).pos=s.pos(p);
        std::set<int> occupied;
        for(auto& u:s.units)occupied.insert(u.pos);
        if(occupied.size()!=s.units.size())continue;
        auto x=run(s,false),y=run(s,true);
        std::cout<<a<<","<<b<<","<<c<<","<<d<<","<<x.winner<<","<<y.winner<<","<<x.round<<","<<y.round
            <<","<<x.diff<<","<<y.diff<<","<<x.timed<<","<<y.timed<<","<<x.retreats<<","<<y.retreats<<","<<x.prisoners<<","<<y.prisoners<<"\n";
    }
}
