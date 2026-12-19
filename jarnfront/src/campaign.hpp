#pragma once
#include "engine.hpp"
#include <memory>
namespace front {
struct Campaign {
    vector<string> raw, completed;
    vector<Scenario> stages;
    std::array<int,2> points{}, prisoners{}, lost{};
    explicit Campaign(const vector<string>&);
    const Scenario& current()const{return stages.at(completed.size());}
    bool finalStage()const{return completed.size()+1==stages.size();}
    std::array<int,2> standings(const Game&)const;
    bool advance(Session&);
    string save(const Session&)const;
    static std::unique_ptr<Campaign> load(std::istream&,Session&);
};
}
