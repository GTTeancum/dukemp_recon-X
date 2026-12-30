// Original synthetic pixels only; independent exact PBGL resource lifecycle.
#include <windows.h>
#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <GL/glext.h>
#include <stdint.h>
#include <string.h>
#include <hal/debug.h>
#include "xbox_pbgl_display.h"
#include "xbox_system.h"
extern "C" unsigned int pbgl_tex_get_used_memory(void);
extern "C" unsigned int pbgl_tex_get_num(void);
struct cycle_t {
    uint32_t before,opened,uploaded,low_deleted,all_deleted,closed;
    uint32_t ids[3],count_full,count_sparse,bytes_full,bytes_sparse;
};
struct receipt_t {
    uint32_t magic[4],version,size,sequence,status,checks,hold;
    uint32_t texture_bytes;cycle_t control,sparse;
    int32_t control_closed_delta,sparse_closed_delta,relative_loss;
    uint32_t reopened,reclosed;
};
extern "C" {
alignas(16) volatile receipt_t duke_gl_sparse_smoke={
    {0x454b5544,0x52415053,0x31455353,0x54504352},1,sizeof(receipt_t),0,0,0,0,0,{}, {},0,0,0,0,0
};
}
static unsigned char pixels[256*256*4];
static bool check(bool ok) {
    if(ok) {++duke_gl_sparse_smoke.checks;return true;}
    duke_gl_sparse_smoke.hold=duke_gl_sparse_smoke.checks+1;return false;
}
static bool cycle(volatile cycle_t &c,bool sparse) {
    c.before=port_xbox_gl1_free_pages();
    if(!check(port_xbox_gl1_open(640,480)))return false;
    c.opened=port_xbox_gl1_free_pages();
    GLuint ids[3]={};glGenTextures(3,ids);
    if(!check(glGetError()==GL_NO_ERROR&&ids[0]&&ids[0]<ids[1]&&ids[1]<ids[2]))return false;
    for(unsigned i=0;i<3;++i) {
        c.ids[i]=ids[i];
        glBindTexture(GL_TEXTURE_2D,ids[i]);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,256,256,0,GL_RGBA,GL_UNSIGNED_BYTE,pixels);
        if(!check(glGetError()==GL_NO_ERROR&&glIsTexture(ids[i])))return false;
    }
    glBindTexture(GL_TEXTURE_2D,0);glFinish();
    c.uploaded=port_xbox_gl1_free_pages();
    c.count_full=pbgl_tex_get_num();c.bytes_full=pbgl_tex_get_used_memory();
    if(!check(c.opened>=c.uploaded+192&&c.count_full==4))return false;
    glDeleteTextures(1,ids);glFinish();
    c.low_deleted=port_xbox_gl1_free_pages();
    c.count_sparse=pbgl_tex_get_num();c.bytes_sparse=pbgl_tex_get_used_memory();
    if(!check(glGetError()==GL_NO_ERROR&&!glIsTexture(ids[0])&&glIsTexture(ids[1])&&glIsTexture(ids[2])&&c.count_sparse==3&&c.low_deleted>=c.uploaded+64))return false;
    if(!sparse) {
        glDeleteTextures(2,ids+1);glFinish();c.all_deleted=port_xbox_gl1_free_pages();
        if(!check(glGetError()==GL_NO_ERROR&&!glIsTexture(ids[1])&&!glIsTexture(ids[2])&&c.all_deleted>=c.low_deleted+128))return false;
    }
    // Sparse case intentionally leaves exactly two real owned textures for
    // PBGL's documented mode teardown to release. No out-of-band free.
    port_xbox_gl1_close();c.closed=port_xbox_gl1_free_pages();
    return check(c.closed>c.low_deleted);
}
int main() {
    auto &r=duke_gl_sparse_smoke;
    r.texture_bytes=sizeof(pixels);memset(pixels,255,sizeof(pixels));
    bool ok=check(port_xbox_system_start());
    if(ok)ok=cycle(r.control,false);
    if(ok)ok=cycle(r.sparse,true);
    if(ok) {
        r.control_closed_delta=(int32_t)r.control.closed-(int32_t)r.control.before;
        r.sparse_closed_delta=(int32_t)r.sparse.closed-(int32_t)r.sparse.before;
        r.relative_loss=r.control_closed_delta-r.sparse_closed_delta;
        bool opened=port_xbox_gl1_open(640,480);r.reopened=port_xbox_gl1_free_pages();
        if(opened){port_xbox_gl1_close();r.reclosed=port_xbox_gl1_free_pages();}
        ok=check(opened);
    }
    // Terminal receipt distinguishes fully executed diagnostic from actual
    // correctness. Root compares exact control/sparse/reopen page deltas.
    r.status=ok?1:2;__atomic_store_n(&r.sequence,2,__ATOMIC_RELEASE);
    debugPrint("Sparse texture lifecycle %s; checks %u hold %u\n",ok?"observed":"held",r.checks,r.hold);
    for(;;) Sleep(1000);
}
