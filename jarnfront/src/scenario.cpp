#include "engine.hpp"
#include <algorithm>
#include <map>
#include <sstream>
#include <stdexcept>
#include <queue>

namespace front {
int Scenario::pos(string c) const {
    if(c.size()<2 || c.size()>3 || c[0]<'A' || c[0]>='A'+width ||
       c[1]=='0' || c.find_first_not_of("0123456789",1)!=string::npos) return -1;
    int y=std::stoi(c.substr(1))-1;
    return y>=height ? -1 : y*width+c[0]-'A';
}
string Scenario::coord(int p) const {
    return string(1,'A'+p%width)+std::to_string(p/width+1);
}
// Odd rows are offset half a hex east.
vector<int> Scenario::around(int p) const {
    vector<int> out;
    int x=p%width,y=p/width;
    for(int j=-1;j<=1;++j)
        for(int i=-1;i<=1;++i){
            if(j==0 ? i==0 : i==(y%2 ? -1:1)) continue;
            if(x+i>=0 && x+i<width && y+j>=0 && y+j<height)
                out.push_back((y+j)*width+x+i);
        }
    return out;
}
int Scenario::distance(int a,int b) const {
    auto q=[&](int p){return p%width-p/width/2;};
    int dx=q(a)-q(b),dy=a/width-b/width;
    return (abs(dx)+abs(dy)+abs(dx+dy))/2;
}
int Scenario::cost(int p,int type) const {
    const auto t=cells[p];
    if(t=='~') return 999;
    if(t=='F' && types[type].role==Role::armor) return 3;
    return (t=='F'||t=='^') ? 2 : 1;
}
int Scenario::cover(int p) const {
    switch(cells[p]){
    case 'F': case 'T': return 2;
    case '^': return 1;
    default: return 0;
    }
}
string Scenario::terrain(int p) const {
    switch(cells[p]){
    case '~':return "Vatten";
    case '^':return "Höjd";
    case 'F':return "Skog";
    case 'T':return "Bebyggelse";
    case '=':return "Bro";
    case '-':return "Väg";
    default:return "Öppen mark";
    }
}
Scenario Scenario::read(std::istream& f) {
    Scenario s;
    string line,k;
    int n=0;
    auto require=[&](bool ok,string msg){
        if(!ok) throw std::runtime_error("Rad "+std::to_string(n)+" • "+msg);
    };
    auto label=[&](std::istringstream& in,size_t limit){
        string v;
        std::getline(in>>std::ws,v);
        require(!v.empty() && v.size()<=limit,"Kontrollera textlängden");
        return v;
    };
    auto location=[&](std::istringstream& in){
        string v; in>>v;
        int p=s.pos(v);
        require(p>=0 && s.cells[p]!='~',"Ogiltig landruta "+v);
        return p;
    };
    std::map<string,int> types;
    vector<int> taken,placed;
    auto unique=[&](vector<int>& list,int p){
        require(std::find(list.begin(),list.end(),p)==list.end(),"Dubbel placering");
        list.push_back(p);
    };
    while(std::getline(f,line)){
        ++n;
        if(!line.empty() && line.back()=='\r') line.pop_back();
        std::istringstream in(line);
        if(!(in>>k)||k[0]=='#') continue;
        if(k=="front"){
            int v=0;
            require(bool(in>>v>>s.rounds>>s.supply>>s.rescue) && v==1 &&
                    s.rounds>=1 && s.rounds<=60 && s.supply>=1 && s.supply<=40 &&
                    s.rescue>=0 && s.rescue<=50,"Felaktiga spelregler");
        }else if(k=="title") s.title=label(in,54);
        else if(k=="brief") s.brief=label(in,210);
        else if(k=="map"){
            require(s.cells.empty() && bool(in>>s.width>>s.height) &&
                    s.width>=3 && s.width<=18 && s.height>=3 && s.height<=14,"Kartstorlek");
            for(int i=0;i<s.height;i++){
                ++n; string row;
                require(bool(std::getline(f,row)),"Saknar kartrad");
                if(!row.empty()&&row.back()=='\r') row.pop_back();
                require(int(row.size())==s.width && row.find_first_not_of(".F^T~=-")==string::npos,"Fel på kartrad");
                s.cells+=row;
            }
        }else if(k=="side"){
            int a;
            require(bool(in>>a) && (a==0||a==1) && s.base[a]<0,"Ogiltig sida");
            s.base[a]=location(in); unique(taken,s.base[a]);
            s.side[a]=label(in,24);
        }else if(k=="leader"){
            int a;
            string trait;
            require(bool(in>>a>>trait) && (a==0 || a==1) &&
                    (trait=="steady" || trait=="mentor" || trait=="logistics"),"Okänt befäl");
            s.leaders[a]={label(in,26),trait=="steady"?Trait::steady:
                          trait=="mentor"?Trait::mentor:Trait::logistics};
        }else if(k=="profile"){
            int p=location(in),key,morale,xp;
            require(!s.units.empty() && s.units.back().pos==p && bool(in>>key>>morale>>xp)
                 && key>=0 && key<=999 && morale>=0 && morale<=100 && xp>=0 && xp<=99,
                 "Profil ska följa förbandets rad");
            auto& u=s.units.back();
            for(auto& prev:s.units)require(!key || prev.core!=key || prev.side!=u.side,
                                        "Dubbel förbandsidentitet");
            u.core=key;u.morale=morale;u.xp=xp;
            require(!u.watching || !u.panic(),"Panikslaget förband kan inte ligga i bakhåll");
        }else if(k=="type"){
            Type t; string key,role;
            require(bool(in>>key>>role>>t.speed>>t.range>>t.attack>>t.defense>>t.ammo)
                 && !types.count(key) && t.speed>=1 && t.speed<=12 && t.range>=1 && t.range<=8
                 && t.attack>=1 && t.attack<=15 && t.defense>=0 && t.defense<=10
                 && t.ammo>=1 && t.ammo<=30,"Fel i förbandstyp");
            require(role=="foot"||role=="armor"||role=="gun"||role=="scout","Okänd roll");
            t.role=role=="foot"?Role::foot:role=="armor"?Role::armor:role=="gun"?Role::gun:Role::scout;
            t.name=label(in,32);
            types[key]=s.types.size(); s.types.push_back(t);
        }else if(k=="unit"||k=="ambusher"){
            int a; string key;
            require(bool(in>>a>>key) && (a==0||a==1) && types.count(key),"Okänt förband");
            int p=location(in),id=types.at(key); unique(placed,p);
            s.units.push_back({a,id,p,10,s.types[id].ammo});
            if(k=="ambusher"){
                auto role=s.types[id].role;
                require(a==1 && s.cover(p)>=2 && (role==Role::foot || role==Role::scout),
                        "Bakhåll kräver infanteri eller spanare på sida 1 i skog eller bebyggelse");
                s.units.back().watching=true;
            }
            require(s.units.size()<=60,"Högst 60 förband");
        }else if(k=="site"){
            int p=location(in),value;
            unique(taken,p);
            require(bool(in>>value) && value>=1 && value<=20,"Målpoäng");
            s.sites.push_back({p,value,-1,label(in,28)});
        }else if(k=="district"){
            int p=location(in),people,food,water,hospital;
            require(bool(in>>people>>food>>water>>hospital) && people>=1 && people<=50000 &&
                    food>=0 && food<=6 && water>=0 && water<=6 && (hospital==0||hospital==1),
                    "Kontrollera folkmängd, mat, vatten och sjukhus");
            for(auto& d:s.districts)require(d.pos!=p,"Dubbel ort");
            s.districts.push_back({p,people,food,water,bool(hospital)});
        }else if(k=="village"){
            int p=location(in); unique(taken,p);
            s.villages.push_back(p);
        }else require(false,"Okänt kommando "+k);
        string extra;
        require(!(in>>extra),"Extra fält "+extra);
    }
    require(s.rounds>0 && !s.title.empty() && !s.brief.empty() && s.base[0]>=0 &&
            s.base[1]>=0 && !s.sites.empty(),"Ofullständigt scenario");
    vector<bool> seen(s.cells.size());
    std::queue<int> queue;
    queue.push(s.base[0]); seen[s.base[0]]=true;
    while(!queue.empty()){
        int p=queue.front(); queue.pop();
        for(int v:s.around(p)) if(!seen[v] && s.cells[v]!='~'){
            seen[v]=true; queue.push(v);
        }
    }
    for(int p:taken) require(seen[p],"Avskuren plats "+s.coord(p));
    for(auto& d:s.districts)
        require(seen[d.pos] && (s.cells[d.pos]=='T' ||
                std::find(s.villages.begin(),s.villages.end(),d.pos)!=s.villages.end()),
                "Ort kräver by eller bebyggelse");
    int count[2]={};
    for(auto& u:s.units){
        require(seen[u.pos] && u.pos!=s.base[1-u.side],"Felaktig startposition");
        ++count[u.side];
        for(auto& site:s.sites) if(site.pos==u.pos) site.owner=u.side;
    }
    require(count[0]&&count[1],"Båda sidor behöver förband");
    return s;
}
}
