#include "view.hpp"
#include <fstream>
#include <sstream>
#include <algorithm>
namespace front {
static vector<Scenario> parse(const vector<string>& raw){
    vector<Scenario> maps;
    for(auto& text:raw){std::istringstream input(text); maps.push_back(Scenario::read(input));}
    return maps;
}
App::App(vector<string> data,std::filesystem::path path):
    maps(parse(data)),raw(std::move(data)),savePath(path),session(maps.at(0)){
    maps.reserve(5);session=Session(maps.at(0));
    std::ifstream in(savePath.parent_path()/"egen.front");
    if(in && maps.size()<4){
        string data(std::istreambuf_iterator<char>(in),{});
        try {
            std::istringstream f(data);
            auto checked=Scenario::read(f);
            if(std::find(raw.begin(),raw.end(),data)==raw.end()){
                custom=int(maps.size()); maps.push_back(checked);raw.push_back(data);
            }
        }catch(...){notice="Kunde inte läsa egen.front";}
    }
    selectNext();
}
void App::start(int map,bool both){
    index=map; session=Session(maps.at(map)); session.humanBoth=both;
    selected=flash=hover=-1; overlay=0; notice.clear(); selectNext();
}
bool App::ai() const {
    return session.game.winner<0 && session.game.active==1 && !session.humanBoth;
}
void App::selectNext(){
    auto& g=session.game;
    int n=g.units.size();
    if(!ai()) for(int i=1;i<=n;++i){
        int id=(selected+i)%n;
        if(g.ready(id)){selected=id;return;}
    }
    selected=-1;
}
void App::play(Order o){
    auto& g=session.game;
    if(!session.play(o)) return;
    notice.clear();
    flash=o.op==Op::attack?g.units[o.target].pos:o.op==Op::move?o.target:-1;
    if(o.op==Op::end){selected=hover=-1;selectNext();}
    else if(!g.ready(selected)) selectNext();
}
void App::step(){
    if(ai()&&!overlay) play(session.game.think());
}
void App::action(int button){
    auto& g=session.game;
    notice.clear();
    if(button==back){overlay=0;return;}
    if(overlay==editor){
        if(button>=tool && button<tool+12)brush=button-tool;
        if(button==undo && !edits.empty()){draft=edits.back();edits.pop_back();}
        if(button==swapTeam)team=1-team;
        if(button==cycle){brush=11;kind=(kind+1)%draft.types.size();}
        if(button==exportDraft)exportMap();
        if(button==menu)overlay=menu;
        return;
    }
    if(button==help){overlay=overlay==help?0:help;return;}
    if(button==menu){overlay=overlay==menu?0:menu;chooseBoth=session.humanBoth;return;}
    if(overlay==menu){
        if(button==editor && (maps.size()<4||custom>=0)){
            draft=maps[index];draft.title="Eget slag";
            draft.brief="Ta och håll stjärnorna. Den sida som samlat flest poäng vid rundgränsen vinner.";
            overlay=editor;edits.clear();brush=kind=team=0;
        }else if(button==mode) chooseBoth=!chooseBoth;
        else if(button>=scenario && button<scenario+int(maps.size())) start(button-scenario,chooseBoth);
        return;
    }
    if(overlay||ai()) return;
    switch(button){
    case save: {
        try {
            std::filesystem::create_directories(savePath.parent_path());
            auto temp=savePath; temp+=".tmp";
            std::ofstream out(temp);
            out<<raw[index].size()<<"\n"<<raw[index]<<session.serialize();
            out.close();
            if(!out) throw std::runtime_error("write");
            std::filesystem::rename(temp,savePath);
            notice="Partiet sparades";
        }catch(...){notice="Kunde inte spara partiet";}
        break;
    }
    case load: {
        std::ifstream in(savePath);
        size_t length=0;
        notice="Ingen giltig sparfil för de här scenarierna";
        if(!(in>>length)||in.get()!='\n'||length>1048576) break;
        string data(length,' ');
        if(!in.read(data.data(),length)) break;
        auto found=std::find(raw.begin(),raw.end(),data);
        std::ostringstream stream; stream<<in.rdbuf();
        int idx=found-raw.begin();
        if(found==raw.end()){
            try{
                std::istringstream input(data);
                auto embedded=Scenario::read(input);
                Session test(embedded);
                if(!test.restore(stream.str()))break;
                if(custom>=0){
                    idx=custom; maps[idx]=embedded;raw[idx]=data;
                }else if(maps.size()<4){
                    custom=idx; maps.push_back(embedded);raw.push_back(data);
                }else{
                    notice="Starta med färre än fyra kartor för att ladda";break;
                }
                test.game.s=&maps[idx];
                session=std::move(test);
            }catch(...){break;}
        }else{
            Session test(maps[idx]);
            if(!test.restore(stream.str()))break;
            session=std::move(test);
        }
        index=idx; selected=hover=flash=-1;selectNext();
        notice="Sparat parti inläst";
        break;
    }
    case supply:showSupply=!showSupply;break;
    case undo:
        if(session.undo()){selected=flash=-1; selectNext();notice="Senaste ordern ångrad";}
        else notice="Inga fler order att ångra denna tur";
        break;
    case end: if(g.winner<0) play({Op::end});break;
    case hold:play({Op::hold,selected});break;
    case rescue:play({Op::rescue,selected});break;
    case next:selectNext();break;
    }
}
void App::click(int x,int y){
    for(auto h:buttons) if(h.contains(x,y)){action(h.action);return;}
    auto& g=session.game;
    if(overlay==editor){paint(Board(draft).cell(x,y));return;}
    if(overlay || ai() || g.winner>=0) return;
    int p=Board(*g.s).cell(x,y);
    if(p<0) return;
    int id=g.at(p); notice.clear(); flash=-1;
    if(g.ready(id)){selected=id;return;}
    if(id>=0 && g.preview(selected,id).hit) play({Op::attack,selected,id});
    else if(id<0 && g.ready(selected) && g.routes(selected).cost[p]>0) play({Op::move,selected,p});
    else notice=id>=0 && g.units[id].side==g.active?"Förbandet har redan agerat":"Välj en markerad ruta eller ett eget förband";
}
void App::key(int k){
    switch(k){
    case 27:action(back);break;
    case SDLK_F1:case 'h':action(help);break;
    case 'm':action(menu);break;
    case SDLK_F5:action(save);break;
    case SDLK_F9:action(load);break;
    case 'u':action(undo);break;
    case 'f':action(hold);break;
    case 'e':action(rescue);break;
    case 's':action(supply);break;
    case 9:action(next);break;
    case 13:action(end);break;
    }
}
}
