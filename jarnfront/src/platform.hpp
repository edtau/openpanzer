#pragma once
#include <cstdint>
// Prefer distribution headers. Minimal ABI declarations for the amd64 runtime
// build on systems with the shared libraries but without development packages.
#if __has_include(<SDL2/SDL.h>)
#include <SDL2/SDL.h>
#else
extern "C" {
struct SDL_Window; struct SDL_Renderer; struct SDL_Texture;
struct SDL_Keysym { int scancode,sym; uint16_t mod; uint32_t unused; };
struct SDL_KeyboardEvent { uint32_t type,time,window; uint8_t state,repeat,pad[2]; SDL_Keysym keysym; };
struct SDL_MouseButtonEvent { uint32_t type,time,window,which; uint8_t button,state,clicks,pad; int x,y; };
struct SDL_MouseMotionEvent { uint32_t type,time,window,which,state; int x,y,dx,dy; };
union SDL_Event {
    uint32_t type; SDL_KeyboardEvent key; SDL_MouseButtonEvent button;
    SDL_MouseMotionEvent motion; uint64_t padding[7];
};
int SDL_Init(uint32_t);
void SDL_Quit();
const char* SDL_GetError();
SDL_Window* SDL_CreateWindow(const char*,int,int,int,int,uint32_t);
void SDL_SetWindowMinimumSize(SDL_Window*,int,int);
SDL_Renderer* SDL_CreateRenderer(SDL_Window*,int,uint32_t);
int SDL_RenderSetLogicalSize(SDL_Renderer*,int,int);
SDL_Texture* SDL_CreateTexture(SDL_Renderer*,uint32_t,int,int,int);
int SDL_UpdateTexture(SDL_Texture*,const void*,const void*,int);
int SDL_RenderClear(SDL_Renderer*);
int SDL_RenderCopy(SDL_Renderer*,SDL_Texture*,const void*,const void*);
void SDL_RenderPresent(SDL_Renderer*);
int SDL_WaitEventTimeout(SDL_Event*,int);
int SDL_PushEvent(SDL_Event*);
uint32_t SDL_GetTicks();
void SDL_DestroyWindow(SDL_Window*);
void SDL_DestroyRenderer(SDL_Renderer*);
void SDL_DestroyTexture(SDL_Texture*);
}
constexpr int SDL_INIT_VIDEO=32,SDL_WINDOWPOS_CENTERED=0x2fff0000,SDL_WINDOW_RESIZABLE=32,
  SDL_PIXELFORMAT_ARGB8888=0x16362004, SDL_TEXTUREACCESS_STREAMING=1,SDL_QUIT=256,
  SDL_KEYDOWN=768,SDL_MOUSEMOTION=1024,SDL_MOUSEBUTTONDOWN=1025,SDL_WINDOWEVENT=512,
  SDLK_F1=1073741882,SDLK_F5=1073741886,SDLK_F9=1073741890;
#endif
#if __has_include(<cairo/cairo.h>)
#include <cairo/cairo.h>
#else
extern "C" {
struct cairo_t; struct cairo_surface_t;
struct cairo_text_extents_t {double x_bearing,y_bearing,width,height,x_advance,y_advance;};
cairo_surface_t* cairo_image_surface_create(int,int,int);
unsigned char* cairo_image_surface_get_data(cairo_surface_t*);
void cairo_surface_flush(cairo_surface_t*);
int cairo_surface_write_to_png(cairo_surface_t*,const char*);
cairo_t* cairo_create(cairo_surface_t*);
void cairo_destroy(cairo_t*);
void cairo_surface_destroy(cairo_surface_t*);
void cairo_set_source_rgba(cairo_t*,double,double,double,double);
void cairo_paint(cairo_t*);
void cairo_save(cairo_t*); void cairo_restore(cairo_t*);
void cairo_move_to(cairo_t*,double,double); void cairo_line_to(cairo_t*,double,double);
void cairo_new_path(cairo_t*); void cairo_close_path(cairo_t*);
void cairo_arc(cairo_t*,double,double,double,double,double);
void cairo_fill(cairo_t*); void cairo_stroke(cairo_t*);
void cairo_set_line_width(cairo_t*,double);
void cairo_rectangle(cairo_t*,double,double,double,double);
void cairo_translate(cairo_t*,double,double); void cairo_scale(cairo_t*,double,double);
void cairo_select_font_face(cairo_t*,const char*,int,int);
void cairo_set_font_size(cairo_t*,double);
void cairo_text_extents(cairo_t*,const char*,cairo_text_extents_t*);
void cairo_show_text(cairo_t*,const char*);
}
constexpr int CAIRO_FORMAT_ARGB32=0,CAIRO_FONT_SLANT_NORMAL=0,CAIRO_FONT_WEIGHT_BOLD=1,CAIRO_FONT_WEIGHT_NORMAL=0;
#endif
