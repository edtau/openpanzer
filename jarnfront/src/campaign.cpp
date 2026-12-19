#include "campaign.hpp"
#include <algorithm>
#include <map>
#include <sstream>
#include <stdexcept>
namespace front {
using Roles=std::map<std::pair<int,int>,Role>;
Campaign::Campaign(const vector<string>& files):raw(files){
    if(raw.size()<2 || raw.size()>12)throw std::runtime_error("Välj 2–12 slag");
    Roles roster;
    for(auto& file:raw){
        std::istringstream input(file);
        Scenario s=Scenario::read(input);
        Roles stage;
        bool reserve[2]={};
        for(auto& u:s.units){
            if(u.core)stage[{u.side,u.core}]=s.types.at(u.type).role;
            else reserve[u.side]=true;
        }
        if(stages.empty())roster=stage;
        if(stage.empty() || stage!=roster)throw std::runtime_error("Kontrollera kärnförbandens id och roller");
        if(!stages.empty() && (!reserve[0]||!reserve[1]))
            throw std::runtime_error("Båda sidor behöver lokala förband");
        stages.push_back(std::move(s));
    }
}
std::array<int,2> Campaign::standings(const Game& g)const{
    auto totals=points;
    if(g.winner==2){++totals[0];++totals[1];}
    else if(g.winner>=0)totals[g.winner]+=2;
    if(finalStage() && g.winner>=0)
        for(int a:{0,1})totals[a]+=g.politicalBonus(a);
    return totals;
}
bool Campaign::advance(Session& session){
    auto& g=session.game;
    if(g.s!=&current() || g.winner<0 || finalStage())return false;
    auto& next=stages.at(completed.size()+1);
    // Templates always list the complete roster. A missing id in the current
    // battle means it was lost in an earlier battle and must stay absent.
    for(auto& u:next.units)if(u.core){
        auto it=std::find_if(g.units.begin(),g.units.end(),[&](const Unit& old){
            return old.side==u.side && old.core==u.core;
        });
        if(it==g.units.end() || !it->hp){u.hp=0;continue;}
        u.hp=it->hp;
        u.xp=it->xp;
        u.morale=std::min(100,it->morale+20);
        if(u.panic())u.watching=false;
    }
    next.units.erase(std::remove_if(next.units.begin(),next.units.end(),
                     [](auto& u){return !u.hp;}),next.units.end());
    for(auto& m:next.sites){
        m.owner=-1;
        for(auto& u:next.units)if(m.pos==u.pos)m.owner=u.side;
    }
    for(auto& u:g.units)if(u.core && !u.hp)++lost[u.side];
    for(int a:{0,1})prisoners[a]+=g.prisoners[a];
    int rules=g.rules;
    if(rules>=4)next.inherited=g.legacy();
    points=standings(g);
    completed.push_back(session.serialize());
    bool hotseat=session.humanBoth;
    session=Session(current());
    if(rules==3)session.game=Game(current(),true,3);
    session.humanBoth=hotseat;
    return true;
}
static void put(std::ostream& out,const string& block){
    out<<block.size()<<"\n"<<block;
}
string Campaign::save(const Session& session)const{
    std::ostringstream out;
    out<<"JFC1 "<<raw.size()<<" "<<completed.size()<<"\n";
    for(auto& v:raw)put(out,v);
    for(auto& v:completed)put(out,v);
    put(out,session.serialize());
    return out.str();
}
static string block(std::istream& in){
    size_t n;
    if(!(in>>n) || n>1048576 || in.get()!='\n')throw std::runtime_error("Ogiltig blockstorlek");
    string value(n,' ');
    if(!in.read(value.data(),n))throw std::runtime_error("Avklippt sparfil");
    return value;
}
std::unique_ptr<Campaign> Campaign::load(std::istream& in,Session& destination){
    string tag;int count,index;
    if(!(in>>tag>>count>>index) || tag!="JFC1" || count<2 || count>12 || index<0 || index>=count)
        throw std::runtime_error("Ogiltigt fälttåg");
    vector<string> raw;
    for(int i=0;i<count;++i)raw.push_back(block(in));
    auto series=std::make_unique<Campaign>(raw);
    Session restored(series->current());
    for(int i=0;i<=index;++i){
        int previous=restored.game.rules;
        if(!restored.restore(block(in)) || restored.game.rules<3 ||
           (i>0 && restored.game.rules!=previous) ||
           (i<index && !series->advance(restored)))throw std::runtime_error("Fel i orderhistoriken");
    }
    if(in>>tag)throw std::runtime_error("Extra data");
    destination=std::move(restored);
    return series;
}
}
