#include "view.hpp"
#include <algorithm>
#include <sstream>
namespace front {
namespace {
using std::to_string;
using std::min;
using std::max;
constexpr double pi=3.141592653589793;
constexpr int ink=0x172b32, ivory=0xfffae9, muted=0xacc0ba, mint=0x91e1be,
    gold=0xffcf71, blue=0x19587c, red=0x9f3f2a, sideColor[]={blue,red};
struct Pen {
    cairo_t* c;
    void color(int v,double a=1){cairo_set_source_rgba(c,(v>>16)/255.,((v>>8)&255)/255.,(v&255)/255.,a);}
    void fill(int v,double a=1){color(v,a);cairo_fill(c);}
    void stroke(int v,double w,double a=1){color(v,a);cairo_set_line_width(c,w);cairo_stroke(c);}
    void box(double x,double y,double w,double h,int v,double r=0,double a=1){
        if(!r) cairo_rectangle(c,x,y,w,h);
        else {
            cairo_new_path(c);
            cairo_arc(c,x+w-r,y+r,r,-pi/2,0);
            cairo_arc(c,x+w-r,y+h-r,r,0,pi/2);
            cairo_arc(c,x+r,y+h-r,r,pi/2,pi);
            cairo_arc(c,x+r,y+r,r,pi,pi*1.5);
            cairo_close_path(c);
        }
        fill(v,a);
    }
    void circle(double x,double y,double r,int v,double a=1){
        cairo_arc(c,x,y,r,0,2*pi);fill(v,a);
    }
    void line(double x,double y,double a,double b,int v,double w=1,double alpha=1){
        cairo_move_to(c,x,y);cairo_line_to(c,a,b);stroke(v,w,alpha);
    }
    void poly(std::initializer_list<Point> pts,int v,double a=1){
        for(auto p:pts) cairo_line_to(c,p.x,p.y);
        cairo_close_path(c);fill(v,a);
    }
    void hex(double x,double y,double r){
        cairo_new_path(c);
        for(int i=0;i<6;i++) cairo_line_to(c,x+r*std::sin(pi*i/3),y-r*std::cos(pi*i/3));
        cairo_close_path(c);
    }
    double font(string str,double size,bool bold=false,int face=0){
        cairo_select_font_face(c,face==1?"DejaVu Serif":face==2?"DejaVu Sans Mono":"DejaVu Sans",
                         CAIRO_FONT_SLANT_NORMAL,bold?CAIRO_FONT_WEIGHT_BOLD:CAIRO_FONT_WEIGHT_NORMAL);
        cairo_set_font_size(c,size);
        cairo_text_extents_t ext;
        cairo_text_extents(c,str.c_str(),&ext);return ext.x_advance;
    }
    void text(double x,double y,string str,double size,int v,bool bold=false,int align=0,double limit=2000,int face=0){
        double w=font(str,size,bold,face);
        if(w>limit) w=font(str,size*limit/w,bold,face);
        color(v);cairo_move_to(c,x-align*w/2,y);cairo_show_text(c,str.c_str());
    }
    void wrap(double x,double y,string str,int width,int size,int gap,int v){
        std::istringstream words(str); string word,row;
        while(words>>word){
            if(font(row+" "+word,size)>width && !row.empty()){
                text(x,y,row,size,v,false,0,width);row.clear(); y+=gap;
            }
            row+=(row.empty()?"":" ")+word;
        }
        text(x,y,row,size,v,false,0,width);
    }
    void tree(double x,double y,double h){
        circle(x+1,y+h*.09,h*.32,0x24432b,.21);
        box(x-1,y-4,2,7,0x544e32);
        poly({{x,y-h},{x-h*.46,y},{x+h*.46,y}},0x365a43);
        poly({{x,y-h},{x-h*.46,y},{x,y-2}},0x658454);
        poly({{x,y-h*1.17},{x-h*.35,y-h*.39},{x+h*.35,y-h*.39}},0x49704e);
    }
    void tile(const Scenario& s,int p,Point m,double r){
        char t=s.cells[p]; double x=m.x,y=m.y;
        int grass[]={0xc9cd99,0xd3d19e,0xc0c895,0xd8d3a6,0xc7d09f};
        int v=t=='~'||t=='='?0x72a6ae:t=='F'?0x93ac76:t=='^'?0xc5b785:
              t=='T'?0xdcc8a0:grass[(p*17+p/5)%5];
        hex(x,y,r+.5);fill(v);
        cairo_save(c);cairo_translate(c,x,y);cairo_scale(c,r/44,r/44);
        uint32_t seed=p*47+31;
        auto jitter=[&](int n){seed=seed*1664525u+1013904223u;return int((seed>>13)%n);};
        for(int i=0;i<64;i++){
            int a=jitter(68)-34,b=jitter(68)-34;
            if(std::abs(a)+std::abs(b)*1.732<70)
                line(a,b,a+1+jitter(4),b-1,i%3?ink:ivory,1,.11);
        }
        if(t=='F'){
            for(int j=0;j<3;j++) for(int i=0;i<3;i++)
                tree(-20+18*i+3*(j%2)+jitter(6),-10+j*17+jitter(3),14+jitter(7));
        }else if(t=='~'||t=='='){
            for(int i=-2;i<=2;++i){
                double a=jitter(20)-22,b=11*i;
                for(int j=0;j<4;j++) line(a+j*6,b+j%2*2,a+j*6+6,b+2-j%2*2,ivory,1.5,.58);
            }
        }else if(t=='^'){
            for(auto a: {Point{-13,13},Point{11,8}}){
                poly({{a.x-21,a.y},{a.x,a.y-32},{a.x+21,a.y}},0x967f50);
                poly({{a.x-21,a.y},{a.x,a.y-32},{a.x-4,a.y}},0xead8a2);
                for(int j=0;j<4;j++)line(a.x-1+j*3,a.y-13+j*3,a.x+5+j*3,a.y-3,ink,1,.38);
            }
        }else if(t=='T'){
            for(int j=0;j<5;j++){
                double a=-22+j%3*16+6*(j/3),b=-13+21*(j/3);
                box(a,b,13,12,0xffe6bc);box(a+5,b+5,4,7,ink);
                poly({{a-2,b},{a+6,b-8},{a+15,b}},0x9d5736);
            }
        }else if(t=='.'){
            for(int j=0;j<4;++j){
                int a=jitter(50)-25,b=jitter(46)-23;
                for(int i=0;i<3;i++) line(a,b,a+3*i-2,b-3-jitter(4),0x637b45,1.4,.62);
            }
        }
        if(t=='-'||t=='='){
            box(-38,-6,76,12,0x887550);box(-38,-4,76,8,0xecd4a0);
            if(t=='=') for(int i=-34;i<38;i+=7) box(i,-9,5,18,0x72583e);
        }
        cairo_restore(c);
        hex(x,y,r);stroke(ink,1,.32);
    }
    void icon(Role role,int col){
        if(role==Role::armor){
            box(-16,3,32,8,col,4);box(-12,-3,24,5,col,2);box(-7,-10,14,9,col,3);box(4,-8,15,3,col);
            for(int i=-10;i<15;i+=7)circle(i,7,2,ink);
        }else if(role==Role::foot){
            box(-14,-10,28,20,col,2);box(-12,-8,24,16,ink);
            line(-12,-8,12,8,col,2);line(12,-8,-12,8,col,2);
        }else if(role==Role::gun){
            line(-10,6,14,-10,col,5);circle(-4,5,7,col);circle(-4,5,3,ink);line(-4,5,-16,10,col,3);
        }else{
            for(int j:{-6,3}){
                line(-13,j+7,0,j-2,col,4);line(0,j-2,13,j+7,col,4);
            }
        }
    }
    void token(const Unit& u,Role role,Point p,double scale,bool selected,bool target,bool spent){
        cairo_save(c);cairo_translate(c,p.x,p.y);cairo_scale(c,scale,scale);
        box(-33,-17,66,43,ink,8,.35);
        if(selected||target) box(-36,-24,72,48,target?0xff653b:gold,8);
        box(-33,-21,66,42,spent?0x94a39e:ivory,6);
        box(-31,-19,62,38,sideColor[u.side],5);
        if(spent) box(-31,-19,62,38,ink,5,.44);
        cairo_save(c);cairo_translate(c,-11,-1);icon(role,ivory);cairo_restore(c);
        text(17,5,to_string(u.hp),16,ivory,true,1,24);
        for(int i=0;i<10;i++)box(-26+i*5.3,13,4,3,i<u.hp?(u.hp<4?gold:ivory):ink);
        if(u.dug) box(-23,-24,46,5,gold,2);
        if(!u.ammo) {circle(29,-17,8,gold); text(29,-13,"!",12,ink,true,1);}
        cairo_restore(c);
    }
};
}
void App::draw(cairo_t* c){
    Pen d{c};
    int eye=viewer();
    auto g=session.game.observed(eye);
    auto& intel=g.intel[eye];
    auto& s=*g.s;Board b(s);
    bool live=g.winner<0, ours=live&&!ai(), sel=g.ready(selected);
    int side=g.active;
    auto paths=g.routes(selected);
    auto net=g.supplyMap(eye);
    buttons.clear();
    auto btn=[&](int id,int x,int y,int w,int h,string label,bool active=true,int bg=0x30474c,int fg=ivory){
        Hit hit{double(x),double(y),double(w),double(h),id};
        if(active) buttons.push_back(hit);
        d.box(x,y,w,h,active?bg:0x23383d,6);
        if(active && hit.contains(mx,my)) d.box(x,y,w,h,ivory,6,.16);
        d.text(x+w*.5,y+h*.5+5,label,15,active?fg:0x829394,true,1,w-14);
    };
    if(overlay==handover){
        d.box(0,0,W,H,ink);
        d.text(W/2,300,"LÄMNA ÖVER TILL",16,muted,true,1);
        d.text(W/2,372,s.side[side],44,ivory,true,1,840,1);
        d.text(W/2,426,"Runda "+to_string(g.turn)+" av "+to_string(s.rounds),21,mint,true,1);
        btn(back,471,493,378,58,"Visa min karta     ↵",true,gold,ink);
        return;
    }
    if(overlay==editor){
        Board board(draft);
        d.box(0,0,W,H,ink);
        d.box(0,88,964,682,0xe8e3cc);
        d.text(32,55,"Kartverkstad",29,ivory,true,0,320,1);
        d.text(337,54,"Utgångspunkt   /   "+s.title,17,muted,true,0,587);
        btn(back,995,22,294,43,"Tillbaka utan att spara");
        for(int p=0;p<int(draft.cells.size());++p) d.tile(draft,p,board.center(p),board.r);
        for(auto& u:draft.units){
            auto center=board.center(u.pos);
            d.token(u,draft.types[u.type].role,center,board.r/44,false,false,false);
            if(u.watching){
                d.circle(center.x-board.r*.6,center.y-board.r*.4,11,ink);
                d.text(center.x-board.r*.6,center.y-board.r*.4+4,"B",12,gold,true,1);
            }
        }
        auto tag=[&](int p,string label,int col,int fg){
            auto v=board.center(p);double y=v.y-board.r*.66;
            double w=board.r*1.16;
            d.box(v.x-w/2,y-9,w,18,col,4);
            d.text(v.x,y+4,label,12,fg,true,1,w-3);
        };
        for(auto& m:draft.sites)tag(m.pos,"★ "+to_string(m.points),gold,ink);
        for(int p:draft.villages)tag(p,"+"+to_string(draft.rescue),0x22654e,ivory);
        for(int a:{0,1})tag(draft.base[a],"DEPÅ",sideColor[a],ivory);
        int p=board.cell(mx,my);
        if(p>=0){auto v=board.center(p); d.hex(v.x,v.y,board.r-2);d.stroke(ink,3);}
        d.text(990,117,"VERKTYG",13,muted,true);
        const string labels[]={"Öppen mark","Skog","Höjd","Bebyggelse","Vatten","Bro","Väg","Radera","Mål  ★","By  +","Depå","Förband"};
        for(int i=0;i<12;++i)
            btn(tool+i,989+155*(i%2),133+49*(i/2),146,40,labels[i],true,brush==i?gold:0x30474c,brush==i?ink:ivory);
        d.text(990,458,"KLICKA FÖR ATT BYTA",13,muted,true);
        btn(swapTeam,989,472,301,43,"Sida   /   "+draft.side[team],true,sideColor[team]);
        btn(cycle,989,524,301,43,"Typ   /   "+draft.types[kind].name);
        btn(tool+12,989,575,301,39,"Placera eller ta bort bakhåll",true,brush==12?gold:0x30474c,brush==12?ink:ivory);
        d.wrap(990,636,brush==12?"Klicka på rött infanteri eller röda spanare i skog eller bebyggelse för att växla bakhåll.":"Välj verktyg och klicka på kartan. Klicka igen på ett mål för att ändra poäng. Radera tar bort förband först.",300,15,20,ivory);
        d.wrap(990,706,"Spara ersätter egen.front och startar ett nytt parti. Originalkartan och sparfilen finns kvar.",300,15,21,gold);
        btn(undo,24,785,152,40,"Ångra  U",!edits.empty());
        d.text(205,811,notice.empty()?(p<0?(brush==12?"Bakhåll":labels[brush]):draft.coord(p)+"   "+draft.terrain(p)):notice,16,ivory,true,0,735);
        btn(exportDraft,989,782,301,46,"Spara och provspela",true,gold,ink);
        return;
    }
    d.box(0,0,W,H,ink);
    d.box(0,88,964,682,0xe8e3cc);
    d.box(0,0,W,88,0x10232a);
    for(int i=0;i<3;i++) d.line(33+i*10,54,46+i*10,30,gold,5);
    d.text(82,51,"JÄRNFRONT",23,ivory,true);
    d.line(263,22,263,66,muted,1,.4);
    d.text(291,53,(campaign?to_string(campaign->completed.size()+1)+"/"+to_string(campaign->stages.size())+"   ":"")+s.title,26,ivory,true,0,350,1);
    d.text(685,35,"RUNDA",12,muted,true);
    d.text(685,63,to_string(g.turn)+" / "+to_string(s.rounds),21,ivory,true);
    for(int a:{0,1}){
        int x=816+a*242;
        d.box(x,18,224,52,sideColor[a],6);
        d.text(x+15,50,s.side[a],16,ivory,true,0,149);
        d.text(x+207,52,to_string(g.score[a]),23,ivory,true,2,49);
        if(live&&side==a)d.box(x+10,68,204,3,gold);
    }
    for(int i=0;i<s.width;i++) d.text(b.center(i).x,117,string(1,'A'+i),14,ink,true,1);
    for(int i=0;i<s.height;i++) d.text(21,b.center(i*s.width).y+5,to_string(i+1),14,ink,true,1);
    for(int p=0;p<int(s.cells.size());++p) d.tile(s,p,b.center(p),b.r);
    double scale=b.r/44;
    for(int p=0;p<int(s.cells.size());++p){
        auto a=b.center(p);
        if(!intel.light[p]){
            d.hex(a.x,a.y,b.r+.2);d.fill(0x10232a,.58);
        }
        if(showVision && sel){
            auto& observer=g.units[selected];
            if(s.distance(observer.pos,p)<=g.sight(observer) && s.clearLine(observer.pos,p)){
                d.hex(a.x,a.y,b.r-2);d.stroke(0x006159,2.4);
            }
        }
        if(showSupply && s.cells[p]!='~'){
            d.hex(a.x,a.y,b.r-1);d.fill(net[p]>=0?0x27a581:0x562916,net[p]>=0?.34:.44);
        }
        if(paths.cost[p]>0 && !showVision){
            d.hex(a.x,a.y,b.r-2);d.fill(0x54d6b7,.35);
            d.hex(a.x,a.y,b.r-2);d.stroke(0x2d7569,1.8);
            d.circle(a.x,a.y,9*scale,0x184941,.88);
            d.text(a.x,a.y+4*scale,to_string(paths.cost[p]),11*scale,ivory,true,1);
        }
        if(p==flash||p==hover){
            d.hex(a.x,a.y,b.r-2); d.stroke(p==hover?ivory:gold,3.8);
        }
    }
    for(size_t i=0;i<intel.last.size();++i){
        auto& m=intel.last[i];
        if(m.pos<0 || intel.visible[i] || g.at(m.pos)>=0)continue;
        auto a=b.center(m.pos);
        d.circle(a.x,a.y,16*scale,ink,.88);
        d.text(a.x,a.y+6*scale,"?",19*scale,gold,true,1);
    }
    if(hover>=0 && paths.cost[hover]>0 && !showVision){
        auto route=paths.path(hover);
        for(size_t i=1;i<route.size();++i){
            auto a=b.center(route[i-1]),v=b.center(route[i]);
            d.line(a.x,a.y,v.x,v.y,ink,6,.75);d.line(a.x,a.y,v.x,v.y,ivory,2);
        }
    }
    for(int i=0;i<int(g.units.size());++i){
        auto& u=g.units[i]; if(!u.hp)continue;
        d.token(u,s.types[u.type].role,b.center(u.pos),scale,i==selected,g.preview(selected,i).hit,
                u.side==eye&&u.done);
        if(g.rules>=3 && (u.veteran() || u.morale<45)){
            auto a=b.center(u.pos);
            d.circle(a.x+23*scale,a.y+19*scale,10*scale,ink);
            d.text(a.x+23*scale,a.y+23*scale,u.morale<45?"!":"★",12*scale,gold,true,1);
        }
        if(u.scanning || u.watching){
            auto a=b.center(u.pos);
            d.circle(a.x-26*scale,a.y-18*scale,11*scale,ink);
            d.text(a.x-26*scale,a.y-14*scale,u.watching?"B":"R",12*scale,gold,true,1);
        }
    }
    auto badge=[&](int pos,string name,int col,int fg){
        auto a=b.center(pos);double y=a.y-29*scale;
        double w=min(64.,max(32.,d.font(name,11,true)+12))*scale;
        d.box(a.x-w/2,y-9*scale,w,18*scale,col,4*scale);
        d.text(a.x,y+4*scale,name,11*scale,fg,true,1,w-5);
    };
    for(auto& site:g.sites) badge(site.pos,"★ "+to_string(site.points),site.owner<0?gold:sideColor[site.owner],site.owner<0?ink:ivory);
    for(int p:g.villages) badge(p,"+ "+to_string(s.rescue),0x22654e,ivory);
    for(int a:{0,1})badge(s.base[a],"DEPÅ",sideColor[a],ivory);
    if(g.rules>=4){
        vector<int> passing(s.cells.size());
        for(auto& col:g.columns)passing[col.pos]+=col.people;
        for(int p=0;p<int(s.cells.size());++p){
            auto& t=g.towns[p];auto a=b.center(p);
            if(g.blocked(p) && t.damage==2){
                d.hex(a.x,a.y,b.r-4);d.stroke(0xd55c3b,4);
            }
            string tag=t.damage==2?"×":t.damage?"!":t.hospital?"H":"";
            if(g.resistance(p,eye))tag+=" P";
            if(passing[p])tag+=" ›"+to_string(passing[p]);
            if(tag.empty())continue;
            double y=a.y+29*scale;
            double w=min(64.,max(22.,d.font(tag,11,true)+10))*scale;
            d.box(a.x-w/2,y-8*scale,w,17*scale,t.damage?sideColor[1]:ink,4*scale);
            d.text(a.x,y+4*scale,tag,11*scale,t.damage?ivory:passing[p]?gold:mint,true,1,w-4);
        }
    }
    int contacts=0;
    for(auto& u:g.units)if(u.side!=eye && u.hp)++contacts;
    if(notice.empty())d.text(42,747,g.fog?"SIKT   /   "+to_string(contacts)+" synliga fiendeförband":"ÖPPEN KARTA   /   0.1",14,ink,true);
    if(notice.empty())d.text(932,747,showVision?"Markerad kant visar förbandets sikt":showSupply?"Försörjning baserad på kända positioner":
           (g.fog?"Mörkt   utanför sikt      •      ?   senast sedd":"Alla förband syns"),14,ink,true,2,560);
    d.text(990,127,live?(ai()?"Motståndaren agerar":s.side[side]+" har turen"):
           (g.winner==2?"Oavgjort":s.side[g.winner]+" vann"),22,gold,true,0,305);
    d.wrap(990,157,s.brief,300,15,21,ivory);
    d.line(990,219,1294,219,muted,1,.35);
    if(sel){
        auto& u=g.units[selected];auto& t=s.types[u.type];
        d.text(990,244,"VALT FÖRBAND   /   "+s.coord(u.pos)+(g.fog?"     SIKT  "+to_string(g.sight(u)):""),13,muted,true);
        d.text(990,277,t.name,26,ivory,true,0,213,1);
        d.text(1294,276,to_string(u.hp)+" / 10",19,ivory,true,2);
        d.text(990,302,"Anfall "+to_string(t.attack+(g.rules>=3?u.bonus():0))+"     Skydd "+to_string(t.defense)+"     Räckvidd "+to_string(t.range),15,ivory);
        string link=net[u.pos]>=0?"Försörjt":"Avskuret";
        if(g.rules>=3 && g.surrounded(selected))link="Omringat";
        d.text(990,325,"Steg "+to_string(u.moved?0:g.rules>=3&&u.panic()?min(2,t.speed):t.speed)+
            "    Amm. "+to_string(u.ammo)+"/"+to_string(t.ammo)+"    "+link,15,net[u.pos]<0?gold:ivory,false,0,305);
        if(g.rules>=3){
            d.text(990,349,"Moral "+to_string(u.morale)+"     Exp "+to_string(u.xp)+"     "+u.state(),15,u.morale<45?gold:mint,true,0,305);
            d.box(990,357,304,5,0x30474c);
            d.box(990,357,3.04*u.morale,5,u.morale<45?gold:mint);
        }else d.text(990,353,"Äldre regler   0."+to_string(g.rules),14,muted);
    }else{
        d.text(990,274,live?(ai()?"Motståndarens order":"Alla förband har agerat"):"Slaget är avgjort",20,ivory,true,0,308);
        d.wrap(990,315,live?(ai()?"Följ förflyttningar på kartan och se utfallet i loggen.":"Avsluta turen eller ångra din senaste order."):
            (g.timeLimit?
            "Poängen efter sista rundan avgjorde slaget.":"En sida har förlorat alla sina förband."),294,16,24,muted);
    }
    d.box(987,370,310,96,0x0f242a,7);
    int other=hover<0?-1:g.at(hover);
    auto h=g.preview(selected,other);
    string row1="Order",row2="Välj ett förband eller en grön ruta.",row3="Hjälp och regler finns under F1.";
    if(ai()){row1="Motståndarens tur";row2="Du ser bara dina egna observationer.";row3="Vänta på nästa tur.";}
    else if(hover>=0){
        row1=s.coord(hover)+"   "+s.terrain(hover);
        for(auto& site:g.sites) if(site.pos==hover)row1=s.coord(hover)+"   "+site.name+"   +"+to_string(site.points);
        row2="Terrängskydd +"+to_string(g.cover(hover));
        row3=net[hover]>=0?"Försörjd ruta":"Utanför försörjningslinjen";
        if(other>=0){
            auto& u=g.units[other];
            row2=s.types[u.type].name+"   "+to_string(u.hp)+" / 10"+(u.dug?"   •   I skydd":"");
            if(g.rules>=3)row2+="   •   Moral "+to_string(u.morale);
            if(h.hit) row3="Anfall   −"+to_string(h.hit)+" fiende   /   −"+to_string(h.counter)+" eget";
            else if(u.watching)row3="Bakhåll upptäckt";
            else if(u.scanning)row3="Aktiv spaning";
            else row3="Ammunition "+to_string(u.ammo)+"   •   Terrängskydd +"+to_string(g.cover(hover));
        }else if(paths.cost[hover]>0){
            row3="Flytta   •   "+to_string(paths.cost[hover])+" steg";
            if(g.zone(hover,1-side))row3+="   •   Fiendezon";
        }
        for(size_t i=0;i<intel.last.size();++i){
            auto& m=intel.last[i];
            if(m.pos==hover && !intel.visible[i] && other<0){
                row2=s.types[m.type].name+" • senast sedd runda "+to_string(m.turn);
                row3="Osäker position";
            }
        }
        if(g.rules>=4){
            auto& t=g.towns[hover];
            if(t.people>=0 || s.cells[hover]=='='){
                if(h.hit)row1=s.coord(hover)+(t.people>0?"   Civil risk   −":"   Skaderisk   −")+
                    to_string(t.damage<2?(t.people>0?5:2):(t.people>0?1:0))+" anseende";
                else if(g.blocked(hover))row1=s.coord(hover)+"   Förstörd bro   •   C";
                else if(t.people>=0)row1=s.coord(hover)+"   "+to_string(t.people)+" inv.   •   "+
                    (t.hospital?"Sjukhus":"Ort")+"   C";
            }
        }
        if(showVision && sel){
            auto& u=g.units[selected];
            int dist=s.distance(u.pos,hover);
            row2="Avstånd "+to_string(dist)+"   /   Sikt "+to_string(g.sight(u));
            row3=dist>g.sight(u)?"Utanför synhåll":s.clearLine(u.pos,hover)?"Fri sikt":"Sikten är blockerad";
        }
    }else if(showVision && sel){
        row1="Förbandets sikt";row2="Peka på en ruta för att pröva sikten.";row3="Tryck V för vanlig karta.";
    }else if(showSupply){row1="Försörjning";row2="Grönt visar depåns räckvidd.";row3="Bruna rutor saknar försörjning.";}
    else if(g.canRescue(selected)){row1="Evakuering möjlig";row2="Hjälp byborna i säkerhet.";row3="Belöning   +"+to_string(s.rescue)+" poäng";}
    else if(sel && g.units[selected].moved){
        row1="Förflyttning klar";row2="Anfall ett rödmarkerat mål eller";
        row3="ta skydd för att avsluta ordern.";
    }
    if(sel && g.rules>=3 && hover<0 && !showVision && !showSupply){
        auto& u=g.units[selected];
        if(u.panic()){
            row1="Panik";row2="Ta skydd eller lämna faran.";
            row3=g.canRally(selected)?"K   Samla förbandet":"Befälets order är använd";
        }else if(!u.moved && !g.canRescue(selected)){
            row1=s.leaders[eye].name;
            row2=s.leaders[eye].ability();
            row3=g.rallied?"Samling använd denna tur":"K   Samla ett förband";
        }
    }
    d.text(1001,395,row1,16,gold,true,0,281);
    d.text(1001,422,row2,15,ivory,false,0,281);
    d.text(1001,447,row3,14,h.hit?gold:mint,true,0,281);
    btn(hold,988,478,147,40,"Ta skydd  F",sel);
    btn(rescue,1145,478,151,40,"Evakuera  E",g.canRescue(selected),mint,ink);
    btn(scan,988,527,147,40,"Spana  R",g.canScan(selected),mint,ink);
    btn(ambush,1145,527,151,40,"Bakhåll  B",g.canAmbush(selected),mint,ink);
    btn(next,988,576,147,40,"Nästa  Tab",sel);
    btn(undo,1145,576,151,40,"Ångra  U",session.canUndo());
    btn(rally,988,625,147,38,"Samla  K",g.canRally(selected),mint,ink);
    btn(staff,1145,625,151,38,"Rapport  P",g.rules>=3);
    int y=690;
    for(int i=max(0,int(g.log.size())-3);i<int(g.log.size());++i){
        d.text(990,y,g.log[i],14,ivory,false,0,302);y+=25;
    }
    if(g.log.empty()) d.text(990,y,"Inga order ännu",15,muted);
    d.box(0,770,W,70,0x10232a);
    btn(menu,20,784,138,42,"Scenario  M");
    btn(help,168,784,110,42,"Hjälp  F1");
    btn(supply,288,784,148,42,"Underhåll  S",true,showSupply?mint:0x30474c,showSupply?ink:ivory);
    btn(save,446,784,116,42,"Spara  F5",!ai());
    btn(load,572,784,124,42,"Ladda  F9",!ai());
    btn(vision,706,784,100,42,"Sikt  V",g.fog&&sel,showVision?mint:0x30474c,showVision?ink:ivory);
    if(g.rules>=4)btn(civilians,816,784,142,42,"Civilt   C",true,mint,ink);
    else d.text(888,811,session.humanBoth?"Två spelare":"Mot datorn",14,muted,true,1);
    btn(live?end:campaign?staff:menu,988,781,308,48,live?(ai()?"Datorn spelar …":"Avsluta turen    ↵"):campaign?"Slagrapport och fälttåg":"Nytt slag",ours||!live,gold,ink);
    if(!notice.empty()){
        d.box(174,720,620,42,ink,8);d.text(484,747,notice,16,ivory,true,1,600);
    }
    if(!overlay)return;
    buttons.clear();d.box(0,0,W,H,0x001318,0,.68);
    if(overlay==civilians || overlay==refugees){
        const auto& record=g.civil;
        const bool transit=overlay==refugees;
        int local=0,sick=0;
        vector<int> places;
        for(int p=0;p<int(g.towns.size());++p){
            auto& t=g.towns[p];
            if(t.people>=0 || s.cells[p]=='=' || (p==s.base[eye] && record.camps[eye]))
                places.push_back(p);
            local+=max(0,t.people);
            sick+=t.patients;
        }
        d.box(93,52,1134,735,ink,16);
        d.text(136,114,transit?"På flykt":"Civilrapport",34,ivory,true,0,450,1);
        d.text(137,145,s.title+"    /    Runda "+to_string(g.turn)+" av "+to_string(s.rounds),16,muted,true,0,490);
        btn(transit?civilians:refugees,726,89,292,46,transit?"←   Orter och broar":"Flyktingströmmar   →",true,mint,ink);
        btn(back,1032,89,150,46,"Stäng  Esc");
        auto card=[&](int i,string name,string value,int color){
            int x=136+211*i;
            d.box(x,173,201,81,0x0f242a,7);
            d.text(x+15,199,name,12,muted,true);
            d.text(x+15,235,value,24,color,true,0,171);
        };
        card(0,"BOENDE  /  VÅRDBEHOV",to_string(local)+"  /  "+to_string(sick),ivory);
        card(1,"PÅ VÄG  /  I LÄGER",to_string(g.travelling())+"  /  "+to_string(record.camps[0]+record.camps[1]),gold);
        card(2,"I SÄKERHET TOTALT",to_string(record.sheltered),mint);
        card(3,"ANSEENDE   BLÅ  /  RÖD",to_string(record.reputation[0])+"  /  "+to_string(record.reputation[1]),ivory);
        card(4,"EGNA FÖRNÖDENHETER",to_string(g.stock[eye])+" kvar",mint);
        int length=transit?int(g.columns.size()):int(places.size());
        int first=page*6;
        d.box(136,274,1045,36,0x30474c,5);
        auto heading=[&](int x,string label){d.text(x,298,label,12,ivory,true);};
        heading(150,"RUTA");
        if(transit){
            heading(264,"PERSONER");heading(480,"TILL DEPÅ");heading(687,"ORSAK");heading(940,"FÖRFLYTTNING");
        }else{
            heading(226,"PLATS");heading(375,"INV.");heading(450,"VÅRD");heading(528,"MAT / VATTEN");
            heading(659,"STÖD  B / R");heading(781,"ORDER");
        }
        for(int i=first;i<min(length,first+6);++i){
            int y=340+44*(i-first);
            if((i-first)%2==0)d.box(136,y-27,1045,42,0x203b42,4);
            if(transit){
                auto& c=g.columns[i];
                d.text(150,y,s.coord(c.pos),16,ivory,true);
                d.text(264,y,to_string(c.people),16,gold,true);
                d.text(480,y,s.coord(s.base[c.destination]),16,ivory,true);
                d.text(687,y,c.escorted?"Evakuering":"Strid eller brist",16,ivory);
                d.text(940,y,"Högst 2 rutor / runda",15,mint);
                continue;
            }
            int p=places[i];auto& t=g.towns[p];
            bool camp=p==s.base[eye] && record.camps[eye];
            bool town=t.people>=0;
            string name=camp?"Läger":t.hospital?"Sjukhus":s.cells[p]=='='?"Bro":"Ort";
            if(t.damage)name+=t.damage==2?"  ×":"  !";
            if(g.resistance(p,eye))name+="  P";
            d.text(150,y,s.coord(p),16,ivory,true);
            d.text(226,y,name,15,t.damage?gold:t.hospital?mint:ivory,true,0,134);
            d.text(375,y,town?to_string(t.people):"–",15,ivory,true,0,68);
            d.text(450,y,town?to_string(t.patients):"–",15,t.patients?gold:muted);
            if(town){
                d.text(528,y,to_string(t.food)+"   /   "+to_string(t.water),15,min(t.food,t.water)<2?gold:ivory,true);
                d.text(659,y,to_string(t.trust[0])+"  /  "+to_string(t.trust[1]),15,g.resistance(p,eye)?gold:ivory,true);
            }
            int x=780;
            auto order=[&](Op op,string label){
                btn(relief+256*(int(op)-int(Op::aid))+p,x,y-22,93,32,label,ours&&g.canCivil({op,selected,p}),mint,ink);
                x+=98;
            };
            if(camp)order(Op::shelter,"Bostad");
            if(town)order(Op::aid,"Hjälp");
            if(t.damage)order(Op::repair,"Laga");
            if(t.hospital)order(Op::treat,"Vårda");
            if(!town && !t.damage && !camp)d.text(x,y,"Öppen för trafik",14,muted);
        }
        if(!length)d.text(660,443,transit?"Inga grupper är på väg.":"Det finns inga orter eller broar här.",19,muted,true,1);
        if(length>6){
            btn(priorPage,943,581,110,34,"Föreg.",page>0);
            btn(nextPage,1064,581,114,34,"Nästa",first+6<length);
        }
        if(transit){
            d.text(140,602,"I läger vid blå depå   "+to_string(record.camps[0])+"       Vid röd depå   "+to_string(record.camps[1]),16,gold,true);
            d.text(140,641,"Grupper följer öppna landvägar. En förstörd bro kan stoppa dem tills den har lagats.",16,ivory);
            d.text(140,670,"Kvarvarande grupper förs till läger i nästa slag. Välj Bostad vid egen depå för att hjälpa upp till 250.",16,ivory);
        }else{
            string who=sel?s.types[g.units[selected].type].name+"   "+s.coord(g.units[selected].pos):"Inget förband valt";
            d.text(140,604,who+"     /     En order och en förnödenhet per insats på egen ruta eller intill.",15,mint,true,0,787);
            d.text(140,642,"Hjälp ger mat, vatten och vård. Laga återställer ett skadesteg. Vårda ger förbandet upp till 3 styrka.",16,ivory,false,0,1032);
            d.text(140,670,"!   Skadad      ×   Förstörd      P   Partisaner stoppar ert underhåll vid högst 25 i stöd. B / R står för blå och röd.",15,muted,false,0,1035);
        }
        d.line(137,698,1180,698,muted,1,.4);
        string bonus=g.politicalBonus(0)?"Blå +3":g.politicalBonus(1)?"Röd +3":"Ingen bonus";
        d.text(140,742,campaign?"Ett försprång på 10 i anseende ger tre extra poäng efter sista slaget.":"Anseende avgör politiska bonuspoäng i fälttåg. Här gäller slagets vanliga poäng.",16,gold,true,0,802);
        if(campaign)d.text(1177,742,bonus,18,ivory,true,2);
        return;
    }
    d.box(210,81,900,676,ink,14);
    btn(back,960,106,120,40,"Stäng  Esc");
    if(overlay==series){
        d.text(255,144,"Västerleden",34,ivory,true,0,500,1);
        d.text(256,184,to_string(missions.size())+" SLAG    /    "+(chooseBoth?"TVÅ SPELARE":"MOT DATORN"),14,gold,true);
        d.wrap(255,225,"Välj befäl genom att klicka på namnen. Din armé har kärnförband som följer med mellan slagen och lokala förband som stannar på sin karta.",778,17,25,ivory);
        for(int a:{0,1}){
            int x=255+a*416;
            auto officer=leader(a);
            d.box(x,285,387,145,0x0f242a,10);
            d.text(x+19,312,a?"RÖTT BEFÄL":"BLÅTT BEFÄL",13,muted,true);
            btn(a?chooseRed:chooseBlue,x+17,326,353,52,officer.name+"     ›",true,sideColor[a]);
            d.text(x+19,408,officer.ability(),16,ivory,true,0,347);
        }
        d.text(255,481,"Överlevande förband",21,mint,true);
        d.wrap(255,513,"Kärnförband behåller styrka och erfarenhet, får full ammunition och återhämtar 20 moral. Utslagna och tillfångatagna kärnförband försvinner permanent.",778,16,24,ivory);
        d.text(255,598,"Seger ger två fälttågspoäng. Oavgjort ger en per sida. Även efter förlust går du vidare.",16,ivory,false,0,790);
        d.text(255,626,"Efter sista slaget ger ett försprång på minst 10 i anseende tre extra poäng.",16,gold,true,0,790);
        btn(beginSeries,255,648,355,58,"Starta fälttåget",true,gold,ink);
        d.text(637,683,"F5 sparar hela fälttåget.",16,muted);
        return;
    }
    if(overlay==staff){
        const auto& real=session.game;
        const auto& cmd=s.leaders[eye];
        d.text(255,134,live?"Stabsrapport":"Slagrapport",30,ivory,true,0,425,1);
        d.text(255,164,s.title+"    /    "+s.side[eye]+"    /    "+cmd.name+"   •   "+cmd.ability(),16,mint,true,0,810);
        vector<int> roster;
        int lost=0,held=0;
        for(int i=0;i<int(real.units.size());++i){
            auto& u=real.units[i];
            if(u.side!=eye)continue;
            roster.push_back(i);
            if(!u.hp)++lost;
            held+=u.captured;
        }
        d.text(255,201,"Förlorade förband  "+to_string(lost)+"      Reträtter  "+to_string(g.retreats[eye])+
            "      Egna i fångenskap  "+to_string(held)+"      Tagna fångar  "+to_string(g.prisoners[eye]),15,gold,true,0,795);
        d.box(250,220,820,34,0x30474c,4);
        for(auto pair:std::initializer_list<std::pair<int,string>>{{264,"FÖRBAND"},{477,"RUTA"},{555,"STYRKA"},{652,"MORAL"},{743,"EXP"},{817,"STATUS"}})
            d.text(pair.first,243,pair.second,13,ivory,true);
        int start=page*8;
        for(int row=0;row<8 && start+row<int(roster.size());++row){
            int i=roster[start+row];auto& u=real.units[i];int y=280+row*34;
            if(row%2==0)d.box(250,y-22,820,33,0x1e363d,3);
            d.text(264,y,(u.core?"#"+to_string(u.core)+"  ":"")+s.types[u.type].name,15,ivory,true,0,204);
            d.text(477,y,u.hp?s.coord(u.pos):"–",15,ivory);
            d.text(555,y,to_string(u.hp)+" / 10",15,ivory);
            d.text(652,y,u.hp?to_string(u.morale):"–",15,u.morale<45?gold:ivory,true);
            d.text(743,y,to_string(u.xp),15,ivory);
            string state=u.state();
            if(u.hp && g.surrounded(i))state+=" • omringat";
            else if(u.hp && u.isolated)state+=" • isolerat "+to_string(u.isolated);
            d.text(817,y,state,15,!u.hp||u.morale<45?gold:u.veteran()?mint:ivory,true,0,236);
        }
        if(roster.size()>8){
            btn(priorPage,251,533,98,33,"Föreg.",page>0);
            btn(nextPage,360,533,98,33,"Nästa",start+8<int(roster.size()));
        }
        d.text(1061,553,"Fångar räknas i styrkepoäng.  # anger kärnförband.",14,muted,false,2,590);
        if(campaign){
            auto points=campaign->standings(g);
            string label="Slag "+to_string(campaign->completed.size()+1)+" av "+to_string(campaign->stages.size());
            if(!live && campaign->finalStage())label=points[0]==points[1]?"Oavgjort fälttåg":s.side[points[1]>points[0]]+" vann fälttåget";
            d.text(255,598,label,20,ivory,true,0,485);
            d.text(1058,598,"Fälttåg   "+to_string(points[0])+"  –  "+to_string(points[1]),20,gold,true,2);
            int dead=campaign->lost[eye];
            for(auto& u:real.units)if(u.side==eye && u.core && !u.hp)++dead;
            d.text(255,628,"Förlorade kärnförband totalt  "+to_string(dead)+"     Tagna fångar totalt  "+
                to_string(campaign->prisoners[eye]+g.prisoners[eye]),15,muted);
        }else d.text(255,606,"Veteran vid 6 erfarenhet. Skakat under 45 moral. Panik vid 20 eller lägre.",16,ivory,false,0,800);
        if(!live && campaign && !campaign->finalStage())btn(advanceStage,255,661,330,56,"Fortsätt till nästa slag",true,gold,ink);
        else btn(back,255,661,330,56,"Tillbaka till kartan",true,mint,ink);
        if(g.rules>=4 && !campaign)btn(civilians,683,666,371,44,"Öppna civilrapporten   C");
        else if(g.rules>=4 && campaign){
            int bonus=g.politicalBonus(0)+g.politicalBonus(1);
            string result=bonus?(g.politicalBonus(0)?"Blå":"Röd")+string(" +3"):"Ingen bonus";
            btn(civilians,612,666,442,44,"Civilt   C     /     "+string(!live && campaign->finalStage()?"Politisk bonus":"Prognos")+"     "+result);
        }else d.text(1058,694,live?"K samlar ett förband per tur.":"Stäng rapporten och spara med F5.",15,muted,false,2,452);
        return;
    }
    if(overlay==menu){
        d.text(255,157,"Välj slag",34,ivory,true,0,560,1);
        btn(mode,255,190,360,45,chooseBoth?"Två spelare vid samma dator":"Spela mot datorn",true,mint,ink);
        if(!missions.empty())btn(series,632,190,420,45,"Fälttåg   /   Västerleden",true,gold,ink);
        else d.text(635,218,"Klicka för att byta spelläge.",15,muted);
        for(int i=0;i<int(maps.size());++i){
            int top=258+i*77;
            btn(scenario+i,255,top,270,66,maps[i].title,true,gold,ink);
            d.wrap(549,top+18,maps[i].brief,490,15,21,ivory);
        }
        btn(editor,255,648,270,54,"Redigera aktiv karta",!campaign&&(maps.size()<5||custom>=0),mint,ink);
        d.wrap(549,667,"Ett nytt slag ersätter det pågående partiet. Spara med F5 innan du byter om du vill fortsätta senare.",491,15,21,muted);
    }else{
        d.text(255,152,"Fälthandbok",33,ivory,true,0,580,1);
        btn(fieldGuide,660,106,282,40,overlay==help?"Spaning och bakhåll   →":overlay==fieldGuide?"Moral och befäl   →":"←   Grundregler",true,mint,ink);
        int top=202;
        auto rule=[&](string name,string body){
            d.text(255,top,name,17,gold,true);
            d.wrap(447,top,body,610,16,21,ivory);top+=76;
        };
        if(overlay==moraleGuide){
            rule("Moral","Skador, bakhåll, flera fiender och avskuren försörjning sänker moralen. Under 45 förlorar du en anfallspoäng. Ta skydd med F för att återhämta åtta moral.");
            rule("Panik","Vid 20 moral eller lägre efter en träff försöker förbandet dra sig undan. Under panik kan det flytta högst två steg eller ta skydd. Det kan inte anfalla eller ta mål.");
            rule("Kapitulation","Om en fiende står intill och ingen säker reträtt finns vid sammanbrottet ger förbandet upp. Kvarvarande styrka räknas som fångar i rapporten.");
            rule("Veteraner","Sex erfarenhet ger veteranstatus, en extra anfallspoäng och mindre moralförlust vid träff. Stjärnan på brickan visar veteran, utropstecken nedtill visar låg moral.");
            rule("Befäl   K","Välj ett förband och tryck K för att ge det 25 moral en gång per tur. Befäl kan ge extra moral, lära upp veteraner snabbare eller halvera förlusten vid isolering.");
            rule("Rapport   P","Se förbandens styrka, moral, erfarenhet och förluster. Ett nummer med # markerar ett kärnförband. Efter ett slag kan du fortsätta fälttåget här.");
            rule("Fälttåg","Öppna M och välj fälttåg. Överlevande kärnförband följer med. F5 sparar hela fälttåget i samma sparplats som enskilda slag.");
            return;
        }
        if(overlay==fieldGuide){
            rule("Krigsdimma","Mörka rutor är utanför sikt. Alla ser målens ägare, byarnas status och poängen. Dolda förband räknas inte med i vägförslag eller försörjningsprognoser.");
            rule("Sikt   V","Förband ser två rutor, spanare fyra. Höjder ger en extra ruta. Mellanliggande skog, höjd och bebyggelse blockerar sikten. Peka på en ruta för att kontrollera.");
            rule("Spaning   R","Spanare och ryttare får två extra rutors sikt till nästa egna tur och avslöjar bakhåll inom fri sikt. Du kan spana efter att ha flyttat. Ordern avslutar förbandets tur.");
            rule("Bakhåll   B","Infanteri och spanare i skog eller bebyggelse kan vänta i bakhåll med ammunition och utan angränsande fiender. Gäller till nästa egna tur.");
            rule("Överraskning","En dold skytt vid en nyss beträdd ruta stoppar förbandet och skjuter en gång. Vanliga spanare avslöjar bakhåll inom två rutor. Alla ser angränsande fiender.");
            rule("Senast sedd","Ett frågetecken visar en tidigare observation i upp till två rundor. Peka för att se typ och tidpunkt. Artilleri får bara anfalla synliga mål, även med hjälp av annan spanare.");
            rule("Låsta order","Du får inte ångra en order som gav mer sikt, avslöjade en fiende eller utlöste ett bakhåll. En spaningsorder är alltid låst.");
            return;
        }
        rule("Vinn slaget","Gå in på en stjärna för att ta målet. Ägaren får poäng efter varje hel runda tills motståndaren tar över. Flest poäng vid slutet eller sista överlevande sidan vinner.");
        rule("Förflyttning","Klicka på ett eget förband och sedan en grön ruta. Siffran är kostnaden. Fiendens grannrutor stoppar vidare rörelse, utom för spanare. Varje förband får flytta en gång per tur.");
        rule("Strid","Peka på ett rödmarkerat mål för exakt utfall. Klicka för anfall. Artilleri och bågskyttar måste stå still. Höjder och två egna förband intill målet ger anfallsbonus.");
        rule("Skydd   F","Skydd ger +2 i försvar tills du flyttar eller anfaller. Skog och bebyggelse ger +2, höjd +1. I skydd med försörjning och utan angränsande fiender återfår du 2 styrka per tur.");
        rule("Underhåll   S","Depån ger +1 ammunition per tur inom "+to_string(s.supply)+" rutor. En fiende på depån stoppar leveranser. Egna förband kan hålla korridoren öppen genom fiendezoner.");
        rule("Evakuera   E","Flytta till ett grönt plus och välj Evakuera. En by ger poäng en gång. Anfall, evakuering och skydd avslutar förbandets tur. Enter lämnar över turen.");
        if(g.rules>=4)rule("Civilt   C","Välj ett förband intill orten eller bron. C visar hjälp, reparation och sjukvård. Vid högst 25 i lokalt stöd stoppar partisaner underhållet. F5 sparar, F9 laddar, M byter scenario.");
        else rule("Parti","Tab byter förband. U ångrar en order under samma tur. F5 sparar ett parti, F9 läser in det och M öppnar scenarier och tvåspelarläge.");
    }
}
}
