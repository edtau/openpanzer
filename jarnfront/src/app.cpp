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
    if(in && maps.size()<5){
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
    campaign.reset();
    index=map; session=Session(maps.at(map)); session.humanBoth=both;
    selected=flash=hover=-1; overlay=0;showSupply=showVision=false;notice.clear();selectNext();
}
Commander App::leader(int side) const {
    static const Commander offers[2][3]={
        {{"Liv Berg",Trait::steady},{"Noor Lind",Trait::mentor},{"Elsa Sjö",Trait::logistics}},
        {{"Olle Vik",Trait::steady},{"Nils Falk",Trait::mentor},{"Asta Holm",Trait::logistics}}
    };
    return offers[side][side?red:blue];
}
void App::startCampaign(){
    try{
        vector<string> files;
        for(auto& rawMap:missions){
            std::istringstream input(rawMap);
            auto stage=Scenario::read(input);
            for(int i:{0,1})stage.leaders[i]=leader(i);
            files.push_back(stage.write());
        }
        auto fresh=std::make_unique<Campaign>(files);
        session=Session(fresh->current());session.humanBoth=chooseBoth;
        campaign=std::move(fresh);
        selected=hover=flash=-1;showSupply=showVision=false;overlay=0;
        notice="Västerleden   •   Slag 1 av "+std::to_string(missions.size());selectNext();
    }catch(std::exception& e){overlay=0;notice=e.what();}
}
void App::continueCampaign(){
    if(!campaign || !campaign->advance(session))return;
    selected=hover=flash=-1;showSupply=showVision=false;
    overlay=session.humanBoth?handover:0;
    notice="Slag "+std::to_string(campaign->completed.size()+1)+"   •   "+campaign->current().title;
    selectNext();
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
    selected=-1;showVision=false;
}
void App::play(Order o){
    auto& g=session.game;
    int target=-1;
    if(o.op==Op::attack && o.target>=0 && o.target<int(g.units.size()))
        target=g.units[o.target].pos;
    if(!session.play(o)) return;
    notice.clear();
    // A defender may fall back out of sight. Flash only its original hex.
    flash=target;
    if(o.op==Op::move && g.intel[viewer()].visible[o.id])flash=g.units[o.id].pos;
    if(o.op==Op::end){
        showVision=false;
        selected=hover=-1;
        if(session.humanBoth && g.winner<0){
            overlay=handover;
            showSupply=showVision=false;
        }
        selectNext();
    }else if(o.op==Op::move && g.units[o.id].side==viewer() && g.units[o.id].done){
        notice="Bakhåll vid "+g.s->coord(g.units[o.id].pos)+" • förflyttningen avbröts";
        selectNext();
    }else if(o.op==Op::move && g.units[o.id].side==viewer() && g.units[o.id].pos!=o.target){
        notice="Fiendekontakt vid "+g.s->coord(g.units[o.id].pos);
    }
    else if(!g.ready(selected)) selectNext();
}
void App::step(){
    if(ai()&&!overlay) play(session.game.think());
}
void App::action(int button){
    auto& g=session.game;
    notice.clear();
    if(overlay==handover){
        if(button==back || button==end)overlay=0;
        return;
    }
    if((button==civilians || button==refugees) && g.rules>=4 &&
       (!overlay || overlay==staff || overlay==civilians || overlay==refugees)){
        page=0;overlay=overlay==button?0:button;return;
    }
    if(overlay==civilians || overlay==refugees){
        if(button==priorPage && page>0)--page;
        if(button==nextPage)++page;
        if(button>=relief && button<relief+4*256 && !ai()){
            Order order{Op(int(Op::aid)+(button-relief)/256),selected,(button-relief)%256};
            if(g.canCivil(order)){
                overlay=0;play(order);notice=g.log.back();flash=order.target;
            }
        }
        if(button==back)overlay=0;
        return;
    }
    if(button==fieldGuide){overlay=overlay==help?fieldGuide:overlay==fieldGuide?moraleGuide:help;return;}
    if(button==staff && overlay!=editor){
        page=0;overlay=overlay==staff?0:staff;return;
    }
    if(overlay==staff && button==priorPage){if(page>0)--page;return;}
    if(overlay==staff && button==nextPage){++page;return;}
    if(overlay==staff && button==advanceStage){continueCampaign();return;}
    if(overlay==series){
        if(button==chooseBlue)blue=(blue+1)%3;
        if(button==chooseRed)red=(red+1)%3;
        if(button==beginSeries)startCampaign();
        if(button==back)overlay=menu;
        return;
    }
    if(button==back){overlay=0;return;}
    if(overlay==editor){
        if(button>=tool && button<tool+13)brush=button-tool;
        if(button==undo && !edits.empty()){draft=edits.back();edits.pop_back();}
        if(button==swapTeam)team=1-team;
        if(button==cycle){brush=11;kind=(kind+1)%draft.types.size();}
        if(button==exportDraft)exportMap();
        if(button==menu)overlay=menu;
        return;
    }
    if(button==help){overlay=overlay==help||overlay==fieldGuide||overlay==moraleGuide?0:help;return;}
    if(button==menu){overlay=overlay==menu?0:menu;chooseBoth=session.humanBoth;return;}
    if(overlay==menu){
        if(button==series && !missions.empty()){overlay=series;return;}
        if(button==editor && !campaign && (maps.size()<5||custom>=0)){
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
            if(campaign)out<<"0\n"<<campaign->save(session);
            else out<<raw[index].size()<<"\n"<<raw[index]<<session.serialize();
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
        if(!length){
            try{
                auto loaded=Campaign::load(in,session);
                campaign=std::move(loaded);
                selected=hover=flash=-1;showVision=showSupply=false;selectNext();
                if(session.humanBoth && session.game.winner<0)overlay=handover;
                notice="Fälttåget inläst";
            }catch(std::exception& e){notice=e.what();}
            break;
        }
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
                }else if(maps.size()<5){
                    custom=idx; maps.push_back(embedded);raw.push_back(data);
                }else{
                    notice="Starta med färre än fem kartor för att ladda";break;
                }
                test.game.s=&maps[idx];
                session=std::move(test);
            }catch(...){break;}
        }else{
            Session test(maps[idx]);
            if(!test.restore(stream.str()))break;
            session=std::move(test);
        }
        campaign.reset();
        index=idx; selected=hover=flash=-1;showSupply=showVision=false;selectNext();
        if(session.humanBoth && session.game.winner<0)overlay=handover;
        notice=session.game.fog?"Sparat parti inläst":"Äldre parti • öppen karta";
        break;
    }
    case supply:showVision=false;showSupply=!showSupply;break;
    case vision:if(g.fog && g.ready(selected)){showSupply=false;showVision=!showVision;}break;
    case rally:play({Op::rally,selected});break;
    case scan:play({Op::scan,selected});break;
    case ambush:play({Op::ambush,selected});break;
    case undo:
        if(session.undo()){selected=flash=-1; selectNext();notice="Senaste ordern ångrad";}
        else notice=g.locked?"Ordern är låst efter ny information eller turbyte":"Ingen order att ångra";
        break;
    case end: if(g.winner<0) play({Op::end});break;
    case hold:play({Op::hold,selected});break;
    case rescue:play({Op::rescue,selected});break;
    case next:selectNext();break;
    }
}
void App::click(int x,int y){
    if(overlay==handover){
        for(auto h:buttons)if(h.action==back && h.contains(x,y))action(back);
        return;
    }
    for(auto h:buttons) if(h.contains(x,y)){action(h.action);return;}
    auto& g=session.game;
    if(overlay==editor){paint(Board(draft).cell(x,y));return;}
    if(overlay || ai() || g.winner>=0) return;
    int p=Board(*g.s).cell(x,y);
    if(p<0) return;
    int id=g.at(p);if(id>=0 && !g.intel[viewer()].visible[id])id=-1;notice.clear();flash=-1;
    if(g.ready(id)){selected=id;return;}
    if(showVision){notice="Tryck V för att återgå till orderläget";return;}
    if(id>=0 && g.preview(selected,id).hit) play({Op::attack,selected,id});
    else if(id<0 && g.ready(selected) && g.routes(selected).cost[p]>0) play({Op::move,selected,p});
    else notice=id>=0 && g.units[id].side==g.active?"Förbandet har redan agerat":"Välj en markerad ruta eller ett eget förband";
}
void App::key(int k){
    if(overlay==handover){if(k==13)action(back);return;}
    switch(k){
    case 'c':action(overlay==refugees?back:civilians);break;
    case 'p':action(staff);break;
    case 'k':action(rally);break;
    case 'v':action(vision);break;
    case 'r':action(scan);break;
    case 'b':action(ambush);break;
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
