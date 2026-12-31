// Synthetic ordinary PBGL metadata growth; no game data or rendering-state injection.
#include <windows.h>
#include <stdint.h>
#include <string.h>
#include <GL/gl.h>
#define GL_GLEXT_PROTOTYPES
#include <GL/glext.h>
#include "xbox_pbgl_display.h"
#include "xbox_system.h"
extern "C" {
unsigned pbgl_tex_get_cap(void);
unsigned pbgl_tex_get_num(void);
int duke_pbgl_small_request(unsigned);
uint32_t duke_pbgl_owner_storage(unsigned,uint32_t[6]);
uint32_t duke_pbgl_owner_absent(unsigned);
struct census_t {
    uint32_t magic[4],version,size,sequence,event,status,capacity,current_names,
    live_allocs,user_allocs,default_allocs,default_payload,default_physical,
    payload,physical,slack,palette_allocs,small_count,small_payload,small_physical,
    classes[4],small_ideal,shared_payload,shared_physical,metadata_requested,
    free_pages,max_payload,invalids,observations,sample_event_count,event_count,
    alloc_events,free_events,palette_alloc_events,palette_free_events,latest_event;
};
extern volatile census_t duke_xbox_texture_census;
}
static_assert(sizeof(census_t)==168,"existing texture census ABI");
#ifndef DUKEMP_MIP_METADATA_BYTES
#define DUKEMP_MIP_METADATA_BYTES 388
#endif
static_assert(DUKEMP_MIP_METADATA_BYTES==388||DUKEMP_MIP_METADATA_BYTES==148,"exact arm");
struct row_t {
    uint32_t before,opened,initial_names,grown_names,capacity,metadata_requested,
        census_payload,census_physical,full,after_delete,closed,levels,reads,bytes,
        names,storage_checks,migration,replacement,automatic,errors;
};
struct receipt_t{
    uint32_t magic[4],version,size,sequence,status,checks,hold,arm,cycles;
    row_t row[2];
    uint32_t final_free;
};
static_assert(sizeof(receipt_t)==212,"receipt ABI");
extern "C" {alignas(16) volatile receipt_t duke_mip_metadata_receipt={
    {0x454b5544,0x4d50494d,0x314c4758,0x54504352},1,sizeof(receipt_t)
};}
static volatile receipt_t&r=duke_mip_metadata_receipt;
static bool ck(bool v){if(!v){r.hold=r.checks+1;return false;}++r.checks;return true;}
static bool clean(){return glGetError()==GL_NO_ERROR;}
static unsigned char input[512],expected[512],got[520];
struct fmt_t{GLint internal;GLenum upload,read,type;unsigned bpp;};
static const fmt_t formats[]={
    {GL_ALPHA8,GL_ALPHA,GL_ALPHA,GL_UNSIGNED_BYTE,1},
    {GL_LUMINANCE8_ALPHA8,GL_LUMINANCE_ALPHA,GL_LUMINANCE_ALPHA,GL_UNSIGNED_BYTE,2},
    {GL_RGBA8,GL_RGBA,GL_RGBA,GL_UNSIGNED_BYTE,4},
    {GL_RGBA4,GL_RGBA,GL_RGBA,GL_UNSIGNED_SHORT_4_4_4_4,2}
};
static void pattern(unsigned char*p,unsigned n,unsigned seed){
    for(unsigned i=0;i<n;++i)p[i]=(unsigned char)(seed*29u+i*17u+(i>>3));
}
static bool read(volatile row_t&z,const fmt_t&f,unsigned level,unsigned n,const unsigned char*want){
    memset(got,0xa7,sizeof got);glGetTexImage(GL_TEXTURE_2D,level,f.read,f.type,got);
    if(!clean()||memcmp(got,want,n)){++z.errors;return ck(false);}
    for(unsigned i=n;i<sizeof got;++i)if(!ck(got[i]==0xa7))return false;
    ++z.reads;z.bytes+=n;return ck(true);
}
static void setup(GLuint id,unsigned u,bool mips){
    glActiveTexture(GL_TEXTURE0+u);glBindTexture(GL_TEXTURE_2D,id);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D,GL_EXPECT_MIPMAPS_PBGL,mips?1:0);
}
static bool cycle(unsigned k){
    auto&z=r.row[k];z.before=port_xbox_gl1_free_pages();
    if(!ck(duke_pbgl_small_request(1)&&port_xbox_gl1_open(640,480)))return false;
    z.opened=port_xbox_gl1_free_pages();
    GLuint ids[511]={};glGenTextures(4,ids);
    if(!ck(clean()&&pbgl_tex_get_cap()==64u&&pbgl_tex_get_num()==5u))return false;
    z.initial_names=pbgl_tex_get_num();
    for(unsigned u=0;u<4;++u){
        if(!ck(ids[u]==u+1))return false;setup(ids[u],u,true);
        const auto&f=formats[u];
        for(unsigned l=0,w=16,h=8;l<5;++l,w=w>1?w/2:1,h=h>1?h/2:1){
            unsigned n=w*h*f.bpp;pattern(input,n,1+u*7+l);
            glTexImage2D(GL_TEXTURE_2D,l,f.internal,w,h,0,f.upload,f.type,input);
            if(!ck(clean())||!read(z,f,l,n,input))return false;++z.levels;
        }
        uint32_t o[6]={};if(!ck(duke_pbgl_owner_storage(ids[u],o)&&o[2]&&o[3]>=f.bpp*171u))return false;
        ++z.storage_checks;
    }
    unsigned total=4;
    for(unsigned round=0;round<7;++round){
        glGenTextures(64,ids+total);total+=64;
        if(!ck(clean()&&pbgl_tex_get_cap()==128u+64u*round&&pbgl_tex_get_num()==total+1))return false;
    }
    glGenTextures(59,ids+total);total+=59;
    if(!ck(total==511&&pbgl_tex_get_cap()==512&&pbgl_tex_get_num()==512&&clean()))return false;
    z.grown_names=pbgl_tex_get_num();z.capacity=pbgl_tex_get_cap();
    for(unsigned i=0;i<total;++i){if(!ck(ids[i]==i+1&&glIsTexture(ids[i])))return false;++z.names;}
    // Real prior bindings must survive metadata growth without rebinding.
    for(unsigned u=0;u<4;++u){
        glActiveTexture(GL_TEXTURE0+u);const auto&f=formats[u];
        for(unsigned l=0,w=16,h=8;l<5;++l,w=w>1?w/2:1,h=h>1?h/2:1){
            unsigned n=w*h*f.bpp;pattern(expected,n,1+u*7+l);
            if(!read(z,f,l,n,expected))return false;
        }
        // Legal 4x2 partial overwrite, with independent full-image oracle.
        pattern(expected,16*8*f.bpp,1+u*7);
        pattern(input,4*2*f.bpp,99-u);
        for(unsigned y=0;y<2;++y)memcpy(expected+((y+1)*16+2)*f.bpp,input+y*4*f.bpp,4*f.bpp);
        glTexSubImage2D(GL_TEXTURE_2D,0,2,1,4,2,f.upload,f.type,input);
        if(!ck(clean())||!read(z,f,0,16*8*f.bpp,expected))return false;
    }
    // Restore unit 3 by ordinary replacement, then exercise one-to-full mip growth.
    const auto&f=formats[2];setup(ids[3],3,false);pattern(input,64,56);
    glTexImage2D(GL_TEXTURE_2D,0,f.internal,4,4,0,f.upload,f.type,input);
    if(!ck(clean())||!read(z,f,0,64,input))return false;
    setup(ids[3],3,true);pattern(input,16,57);
    glTexImage2D(GL_TEXTURE_2D,1,f.internal,2,2,0,f.upload,f.type,input);
    if(!ck(clean())||!read(z,f,1,16,input))return false;
    pattern(input,4,58);glTexImage2D(GL_TEXTURE_2D,2,f.internal,1,1,0,f.upload,f.type,input);
    if(!ck(clean())||!read(z,f,2,4,input))return false;
    pattern(expected,64,56);if(!read(z,f,0,64,expected))return false;++z.replacement;
    // Actual palette migration of a small ordinary slab owner; content/levels retained.
    uint32_t old[6]={},now[6]={};
    if(!ck(duke_pbgl_owner_storage(ids[3],old)&&old[0]==2))return false;
    unsigned char palette[128]={};
    glColorTableEXT(GL_TEXTURE_2D,GL_RGBA,32,GL_RGBA,GL_UNSIGNED_BYTE,palette);
    if(!ck(clean()&&duke_pbgl_owner_storage(ids[3],now)&&now[0]==1))return false;
    pattern(expected,64,56);if(!read(z,f,0,64,expected))return false;
    pattern(expected,16,57);if(!read(z,f,1,16,expected))return false;
    pattern(expected,4,58);if(!read(z,f,2,4,expected))return false;++z.migration;
    // Existing explicit generate-mipmap path on a legal square RGBA surface.
    // Uniform color is invariant under the original two integer half-averages.
    setup(ids[12],0,false);
    for(unsigned i=0;i<64;++i){input[4*i]=18;input[4*i+1]=93;input[4*i+2]=211;input[4*i+3]=255;}
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,8,8,0,GL_RGBA,GL_UNSIGNED_BYTE,input);
    if(!ck(clean()))return false;
    glGenerateMipmap(GL_TEXTURE_2D);
    if(!ck(clean()))return false;
    for(unsigned lev=0,w=8;lev<4;++lev,w=w>1?w/2:1)
        if(!read(z,f,lev,w*w*4,input))return false;
    ++z.automatic;
    // Eight fresh real allocations guarantee a sampled census at this capacity.
    for(unsigned i=4;i<12;++i){
        setup(ids[i],0,false);pattern(input,4,i);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,1,1,0,GL_RGBA,GL_UNSIGNED_BYTE,input);
        if(!ck(clean())||!read(z,f,0,4,input))return false;
    }
    glFinish();if(!ck(clean()))return false;
    auto&c=duke_xbox_texture_census;
    const uint32_t a=__atomic_load_n(&c.sequence,__ATOMIC_ACQUIRE);
    z.metadata_requested=c.metadata_requested;z.census_payload=c.payload;z.census_physical=c.physical;
    if(!ck(!(a&1u)&&a&&c.version==2&&c.size==168&&c.status==1&&!c.invalids&&
        c.capacity==512&&c.current_names==511&&c.default_allocs==1&&c.default_payload==64&&
        z.metadata_requested==512u*DUKEMP_MIP_METADATA_BYTES&&
        c.payload&&c.physical>=c.payload&&a==__atomic_load_n(&c.sequence,__ATOMIC_ACQUIRE)))return false;
    z.full=port_xbox_gl1_free_pages();
    for(unsigned u=0;u<4;++u){glActiveTexture(GL_TEXTURE0+u);glBindTexture(GL_TEXTURE_2D,0);}
    glFinish();glDeleteTextures(511,ids);glFinish();
    if(!ck(clean()&&pbgl_tex_get_num()==1))return false;
    for(unsigned i=0;i<total;++i)if(!ck(!glIsTexture(ids[i])&&duke_pbgl_owner_absent(ids[i])))return false;
    z.after_delete=port_xbox_gl1_free_pages();
    port_xbox_gl1_close();z.closed=port_xbox_gl1_free_pages();
    if(!ck(!port_xbox_gl1_live()&&!pbgl_tex_get_cap()&&duke_pbgl_small_request(0)))return false;
    ++r.cycles;return true;
}
int main(){
    r.arm=DUKEMP_MIP_METADATA_BYTES;bool ok=ck(port_xbox_system_start());
    for(unsigned i=0;i<2&&ok;++i)ok=cycle(i);
    if(ok)ok=ck(r.cycles==2&&r.row[0].capacity==512&&r.row[1].capacity==512&&
        r.row[0].reads==r.row[1].reads&&r.row[0].bytes==r.row[1].bytes&&
        r.row[0].migration==1&&r.row[1].migration==1&&r.row[0].replacement==1&&r.row[1].replacement==1&&
        r.row[0].automatic==1&&r.row[1].automatic==1);
    r.final_free=port_xbox_gl1_free_pages();r.status=ok?1:2;__atomic_store_n(&r.sequence,2,__ATOMIC_RELEASE);
    for(;;)Sleep(1000);
}
