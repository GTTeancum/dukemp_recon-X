
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <cctype>
#include <algorithm>
#define __cdecl
#define __max(a,b) std::max((a),(b))
static void *mem_sys_realloc(void*p,size_t n){void*q=std::realloc(p,n);if(!q)std::abort();return q;}
static void *mem_sys_alloc(size_t n){void*q=std::malloc(n?n:1);if(!q)std::abort();return q;}
static void mem_sys_free(void*p){std::free(p);}
struct cvar_t{
 char value[64];
 const char*get_value(){return value;}
 void set(const char*s){std::snprintf(value,sizeof(value),"%s",s);}
};
static cvar_t mode_cvar;
static cvar_t *cvar_get(const char*s){if(std::strcmp(s,"r_mode"))std::abort();return &mode_cvar;}
struct arg_t{enum{BUF_SIZE=0x800,MAX_ARGS=0x80};char buf[BUF_SIZE];char*argv[MAX_ARGS];int argc;bool separate(const char*,char,int,bool,bool);};
struct r_mode_t{int x_res,y_res,color_bits,depth_bits,stencil_bits,alpha_bits,refresh;void*user;};
struct r_renderer_t{r_mode_t*mode_table=nullptr;int mode_count=0;void add_mode(int,int,int,int,int,int,int,void*);~r_renderer_t();};
struct graphics_settings_t{int mode=0,tex_quality=2,tex_detail=1,tex_filter=5,effects=2;void set_mode(r_renderer_t*,const char*);};
struct ui_hdl_options_graphics_e{
 r_renderer_t*renderer;int mode_count=0,*modes=nullptr,updated=0,presets=0;graphics_settings_t settings;
 explicit ui_hdl_options_graphics_e(r_renderer_t*r):renderer(r){}
 ~ui_hdl_options_graphics_e(){mem_sys_free(modes);}
 bool has_mode(int);bool is_mode_shown(r_mode_t*);
 void update_mode(){++updated;}void update_preset(){++presets;}
 void build();void cycle();void accept_mode_string();
};
