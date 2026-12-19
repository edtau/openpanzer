#include "engine.hpp"
#include <fstream>
#include <iostream>
using namespace front;
int main(int argc,char** argv){
    for(int i=1;i<argc;++i){
        std::ifstream f(argv[i]);
        Scenario s=Scenario::read(f);
        Session session(s);
        auto& game=session.game;
        while(game.winner<0){
            auto order=game.think();
            if(!session.play(order)||session.history.size()>8000) return 1;
            if(order.op==Op::end) std::cout<<game.score[0]<<"/"<<game.score[1]<<" ";
        }
        std::cout<<s.title<<"  "<<game.winner<<"  "<<session.history.size()<<" orders\n";
        if(getenv("TRACE")) for(auto& l:game.log) std::cout<<l<<"\n";
    }
}
