#include "campaign.hpp"
#include <iostream>
#include <fstream>
#include <sstream>
#include <stdexcept>
using namespace front;
// Evaluate all pairs of commanders for the bundled campaign.
int main(){
    std::cout<<"blue,red,stage1,stage2,stage3,blue_points,red_points,blue_core_lost,red_core_lost,retreats,pow_strength,blue_reputation,red_reputation,sheltered,in_transit,in_camps,damage\n";
    for(auto blue:{"steady","mentor","logistics"})
    for(auto red:{"steady","mentor","logistics"}){
        vector<string> files;
        for(auto name:{"01-vadet","02-heden","03-hamn"}){
            std::ifstream in("campaign/"+string(name)+".front");
            if(!in)throw std::runtime_error("Missing stage");
            string data(std::istreambuf_iterator<char>(in),{});
            files.push_back(data+"\nleader 0 "+blue+" Blue\nleader 1 "+red+" Red\n");
        }
        Campaign series(files);
        Session session(series.current());
        std::cout<<blue<<","<<red;
        int retreat=0,prisoners=0;
        for(;;){
            auto& g=session.game;
            while(g.winner<0)if(!session.play(g.think()))throw std::runtime_error("Illegal AI order");
            std::cout<<","<<g.winner;
            retreat+=g.retreats[0]+g.retreats[1];
            prisoners+=g.prisoners[0]+g.prisoners[1];
            if(!series.advance(session))break;
        }
        auto& g=session.game;
        auto score=series.standings(session.game);
        auto lost=series.lost;
        for(auto& u:session.game.units)if(u.core&&!u.hp)++lost[u.side];
        std::cout<<","<<score[0]<<","<<score[1]<<","<<lost[0]<<","<<lost[1]<<","<<retreat<<","<<prisoners
            <<","<<g.civil.reputation[0]<<","<<g.civil.reputation[1]<<","<<g.civil.sheltered
            <<","<<g.travelling()<<","<<g.civil.camps[0]+g.civil.camps[1]<<","<<g.legacy().repairsDue<<"\n";
    }
}
