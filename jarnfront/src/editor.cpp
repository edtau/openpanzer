#include "view.hpp"
#include <algorithm>
#include <sstream>
#include <fstream>
namespace front {
string Scenario::write() const {
    std::ostringstream out;
    out<<"front 1 "<<rounds<<" "<<supply<<" "<<rescue<<"\ntitle "<<title<<"\nbrief "<<brief<<"\n";
    out<<"map "<<width<<" "<<height<<"\n";
    for(int y=0;y<height;y++)out<<cells.substr(y*width,width)<<"\n";
    for(int i:{0,1})out<<"side "<<i<<" "<<coord(base[i])<<" "<<side[i]<<"\n";
    const char* traits[]={"steady","mentor","logistics"};
    for(int i:{0,1})out<<"leader "<<i<<" "<<traits[int(leaders[i].trait)]<<" "<<leaders[i].name<<"\n";
    for(auto& m:sites) out<<"site "<<coord(m.pos)<<" "<<m.points<<" "<<m.name<<"\n";
    for(int v:villages)out<<"village "<<coord(v)<<"\n";
    for(auto& d:districts)out<<"district "<<coord(d.pos)<<" "<<d.residents<<" "<<d.food
        <<" "<<d.water<<" "<<d.hospital<<"\n";
    const char* names[]={"foot","armor","gun","scout"};
    int k=0;
    for(auto& t:types)out<<"type "<<k++<<" "<<names[int(t.role)]<<" "<<t.speed<<" "
        <<t.range<<" "<<t.attack<<" "<<t.defense<<" "<<t.ammo<<" "<<t.name<<"\n";
    for(auto& u:units){
        out<<(u.watching?"ambusher ":"unit ")<<u.side<<" "<<u.type<<" "<<coord(u.pos)<<"\n";
        if(u.core || u.morale!=80 || u.xp)
            out<<"profile "<<coord(u.pos)<<" "<<u.core<<" "<<u.morale<<" "<<u.xp<<"\n";
    }
    return out.str();
}
void App::paint(int p){
    if(p<0)return;
    auto& e=draft;
    auto& units=e.units;
    auto& sites=e.sites;
    auto& villages=e.villages;
    auto unit=std::find_if(units.begin(),units.end(),[&](auto& u){return u.pos==p;});
    auto site=std::find_if(sites.begin(),sites.end(),[&](auto& m){return m.pos==p;});
    auto village=std::find(villages.begin(),villages.end(),p);
    bool base=e.base[0]==p||e.base[1]==p;
    notice.clear();
    auto old=e;
    if(brush<7){
        char ch=string(".F^T~=-")[brush];
        if(ch=='~'&&(base||unit!=units.end()||site!=sites.end()||village!=villages.end())){
            notice="Flytta eller radera innehållet först";return;
        }
        e.cells[p]=ch;
        if(unit!=units.end() && e.cover(p)<2)unit->watching=false;
    }else if(brush==7){
        if(unit!=units.end()) units.erase(unit);
        else if(village!=villages.end())villages.erase(village);
        else if(site!=sites.end())sites.erase(site);
        else{notice="Flytta en depå med verktyget Depå";return;}
    }else if(e.cells[p]=='~'){notice="Välj en landruta";return;}
    else if(brush==8){
        if(base||village!=villages.end()){notice="Platsen är upptagen";return;}
        if(site==sites.end())sites.push_back({p,1,-1,"Mål "+e.coord(p)});
        else site->points=site->points%5+1;
    }else if(brush==9){
        if(base||site!=sites.end()||village!=villages.end()){notice="Platsen är upptagen";return;}
        if(!e.rescue)e.rescue=4;
        villages.push_back(p);
    }else if(brush==12){
        if(unit==units.end() || unit->side!=1 || e.cover(p)<2 ||
          (e.types[unit->type].role!=Role::foot && e.types[unit->type].role!=Role::scout)){
            notice="Välj rött infanteri eller röda spanare i skog eller bebyggelse";return;
        }
        unit->watching=!unit->watching;
    }else if(brush==10){
        if(base||site!=sites.end()||village!=villages.end()||(unit!=units.end()&&unit->side!=team)){
            notice="Platsen är upptagen";return;
        }
        e.base[team]=p;
    }else{
        if(e.base[1-team]==p){notice="Motståndarens depå";return;}
        if(unit!=units.end())units.erase(unit);
        units.push_back({team,kind,p,10,e.types[kind].ammo});
    }
    if(e.cells[p]!='T' && std::find(villages.begin(),villages.end(),p)==villages.end())
        e.districts.erase(std::remove_if(e.districts.begin(),e.districts.end(),
                          [p](auto& d){return d.pos==p;}),e.districts.end());
    if(edits.size()>=80)edits.erase(edits.begin());
    edits.push_back(std::move(old));
}
void App::exportMap(){
    try{
        string data=draft.write();std::istringstream input(data);
        Scenario verified=Scenario::read(input);
        auto file=savePath.parent_path()/"egen.front";
        std::filesystem::create_directories(file.parent_path());
        auto tmp=file;tmp+=".tmp";
        std::ofstream out(tmp);out<<data;out.close();
        if(!out)throw std::runtime_error("Kunde inte spara scenariot");
        std::filesystem::rename(tmp,file);
        if(custom<0){
            custom=int(maps.size());maps.push_back(verified);raw.push_back(data);
        }else{maps[custom]=verified;raw[custom]=data;}
        start(custom,chooseBoth);
        notice="Eget scenario sparat och startat";
    }catch(std::exception& e){notice=e.what();}
}
}
