#include "view.hpp"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <cstdlib>
#include <stdexcept>
namespace fs=std::filesystem;
using namespace front;
static string readFile(const fs::path& path){
    std::ifstream in(path);
    if(!in || fs::file_size(path)>1048576) throw std::runtime_error("Kan inte läsa "+path.string());
    return string(std::istreambuf_iterator<char>(in),{});
}
static void check(bool ok){if(!ok)throw std::runtime_error(SDL_GetError());}
int main(int argc,char** argv) try {
    auto root=fs::canonical("/proc/self/exe").parent_path();
    auto dir=root/"scenarios";
    if(!fs::is_directory(dir)) dir=root.parent_path()/"share/jarnfront/scenarios";
    auto campaignDir=dir.parent_path()/"campaign";
    string png; bool smoke=false,begin=false;
    vector<fs::path> paths;
    for(int i=1;i<argc;++i){
        string a=argv[i];
        if(a=="--screenshot" && i+1<argc) png=argv[++i];
        else if(a=="--campaign")begin=true;
        else if(a=="--campaign-dir" && i+1<argc){campaignDir=argv[++i];begin=true;}
        else if(a=="--smoke")smoke=true;
        else if(a=="--help"){std::cout<<"jarnfront [scenario.front ...] [--campaign] [--campaign-dir katalog] [--screenshot bild.png]\n";return 0;}
        else paths.push_back(a);
    }
    if(paths.empty()){
        for(auto& file:fs::directory_iterator(dir)) if(file.path().extension()==".front")paths.push_back(file.path());
        std::sort(paths.begin(),paths.end());
    }
    if(paths.empty()||paths.size()>4) throw std::runtime_error("Välj ett till fyra scenarier.");
    vector<string> data;
    for(auto& path:paths) data.push_back(readFile(path));
    fs::path home=getenv("HOME")?getenv("HOME"):".";
    fs::path state=getenv("XDG_STATE_HOME")?fs::path(getenv("XDG_STATE_HOME")):home/".local/state";
    App app(data,state/"jarnfront/parti.jf");
    if(fs::is_directory(campaignDir)){
        vector<fs::path> stages;
        for(auto& file:fs::directory_iterator(campaignDir))
            if(file.path().extension()==".front")stages.push_back(file.path());
        std::sort(stages.begin(),stages.end());
        for(auto& path:stages)app.missions.push_back(readFile(path));
    }
    if(begin){
        app.startCampaign();
        if(!app.campaign)throw std::runtime_error(app.notice);
    }
    auto surface=cairo_image_surface_create(CAIRO_FORMAT_ARGB32,W,H);
    auto c=cairo_create(surface);
    app.draw(c);
    if(!png.empty()){
        if(cairo_surface_write_to_png(surface,png.c_str()))throw std::runtime_error("PNG-fel");
        cairo_destroy(c);cairo_surface_destroy(surface);return 0;
    }
    check(SDL_Init(SDL_INIT_VIDEO)==0);
    auto window=SDL_CreateWindow("Järnfront",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,1100,700,SDL_WINDOW_RESIZABLE);
    check(window); SDL_SetWindowMinimumSize(window,792,504);
    auto renderer=SDL_CreateRenderer(window,-1,0);
    check(renderer);
    check(!SDL_RenderSetLogicalSize(renderer,W,H));
    auto tex=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,W,H);
    check(tex);
    bool running=true,dirty=true;
    uint32_t last=SDL_GetTicks();
    if(smoke){
        for(int k:std::initializer_list<int>{'h',27,'m',27,'c',27,9,'f','u',13}){
            SDL_Event e{}; e.type=SDL_KEYDOWN;e.key.keysym.sym=k;check(SDL_PushEvent(&e)==1);
        }
    }
    while(running){
        if(dirty){
            app.draw(c);cairo_surface_flush(surface);
            check(!SDL_UpdateTexture(tex,nullptr,cairo_image_surface_get_data(surface),W*4));
            SDL_RenderClear(renderer);check(!SDL_RenderCopy(renderer,tex,nullptr,nullptr));
            SDL_RenderPresent(renderer);dirty=false;
        }
        SDL_Event event{};
        bool autoPlay=app.ai()&&!app.overlay;
        if(SDL_WaitEventTimeout(&event,autoPlay?(smoke?1:45):500)){
            switch(event.type){
            case SDL_QUIT:running=false;break;
            case SDL_WINDOWEVENT:dirty=true;break;
            case SDL_MOUSEMOTION:
                app.mx=event.motion.x;app.my=event.motion.y;
                app.hover=Board(*app.session.game.s).cell(app.mx,app.my);
                dirty=true;break;
            case SDL_MOUSEBUTTONDOWN:
                if(event.button.button==1) app.click(event.button.x,event.button.y);
                dirty=true;break;
            case SDL_KEYDOWN:if(!event.key.repeat) app.key(event.key.keysym.sym);dirty=true;break;
            }
        }
        if(app.ai()&&!app.overlay && (smoke||SDL_GetTicks()-last>=380)){
            last=SDL_GetTicks();app.step();dirty=true;
        }
        if(smoke && app.session.game.turn==2){std::cout<<"SDL OK\n";running=false;}
        if(smoke && SDL_GetTicks()-last>8000)throw std::runtime_error("SDL timeout");
    }
    SDL_DestroyTexture(tex);SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);SDL_Quit();
    cairo_destroy(c);cairo_surface_destroy(surface);
    return 0;
}catch(std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
