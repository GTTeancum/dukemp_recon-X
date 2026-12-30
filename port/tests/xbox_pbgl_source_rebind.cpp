// Detached actual GL-name reuse and source-style per-unit release/rebind.
// Synthetic pixels only; no game data, screenshots, or framebuffer readbacks.
#include <windows.h>
#include <stdint.h>
#include <string.h>
#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <GL/glext.h>
#include "xbox_pbgl_display.h"
#include "xbox_pbgl_compat.h"
#include "xbox_system.h"
#include <hal/debug.h>

extern "C" uint32_t duke_pbgl_owner_physical(unsigned id);
extern "C" uint32_t duke_pbgl_owner_absent(unsigned id);
struct receipt_t {
    uint32_t magic[4],version,size,sequence,status,checks,hold;
    uint32_t ids[4],reads,bytes,mismatches,unbound_checks,rebinds,frees,query_checks,absent_checks;
    uint32_t before,opened,deleted,closed,uploaded;
    uint32_t allocate_before[4],allocate_after[4],allocate_bytes[4],
             release_before[4],release_after[4],release_bytes[4],release_pages[4];
};
static_assert(sizeof(receipt_t)==220,"rebind receipt");
extern "C" {
alignas(16) volatile receipt_t duke_pbgl_rebind_smoke={
    {0x454b5544,0x444e4942,0x314c4758,0x54504352},1,sizeof(receipt_t)
};
}
namespace {
auto &r=duke_pbgl_rebind_smoke;
GLuint current[4]={};
unsigned char pixels[512*512*4],readback[512*512*4];
bool ck(bool yes) {
    if(yes){++r.checks;return true;}
    if(!r.hold)r.hold=r.checks+1;
    return false;
}
bool gck(bool yes) {return ck(glGetError()==GL_NO_ERROR&&yes);}
bool owner(GLuint id,uint32_t expected) {
    ++r.query_checks;return gck(duke_pbgl_owner_physical(id)==expected);
}
bool absent(GLuint id,bool expected) {
    ++r.absent_checks;return gck(duke_pbgl_owner_absent(id)==(expected?1u:0u));
}
void bind(unsigned u,GLuint id) {
    port_xbox_gl1_active(GL_TEXTURE0+u);
    port_xbox_gl1_bind(GL_TEXTURE_2D,id);
    current[u]=id;++r.rebinds;
}
bool unbound(unsigned u) {
    port_xbox_gl1_active(GL_TEXTURE0+u);
    GLint v=-1;glGetTexParameteriv(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,&v);
    ++r.unbound_checks;
    return ck(!current[u]&&v==-1&&glGetError()==GL_INVALID_OPERATION);
}
unsigned char value(unsigned pattern,unsigned p,unsigned c) {
    if(c==3)return 255;
    return (unsigned char)(pattern*79u+p*3u+c*41u);
}
bool upload(unsigned u,GLuint id,unsigned extent,unsigned pattern) {
    // A and C deliberately match the currently failing 512x512 source
    // RGB->RGB8 storage request, without using any game pixels.
    const bool rgb=extent==512;
    const unsigned components=rgb?3u:4u;
    bind(u,id);
    port_xbox_gl1_expect_mips(false);
    for(unsigned p=0;p<extent*extent;++p)
        for(unsigned c=0;c<components;++c)pixels[p*components+c]=value(pattern,p,c);
    if(!ck(r.uploaded<4))return false;
    const unsigned slot=r.uploaded;
    r.allocate_before[slot]=port_xbox_gl1_free_pages();
    port_xbox_gl1_image(GL_TEXTURE_2D,0,rgb?GL_RGB8:GL_RGBA8,extent,extent,0,
                        rgb?GL_RGB:GL_BGRA,GL_UNSIGNED_BYTE,pixels);
    r.allocate_after[slot]=port_xbox_gl1_free_pages();
    ++r.query_checks;r.allocate_bytes[slot]=duke_pbgl_owner_physical(id);
    ++r.uploaded;
    const uint32_t expected=extent*extent*4u;
    return gck(r.allocate_bytes[slot]==expected&&
        r.allocate_before[slot]>=r.allocate_after[slot]&&
        r.allocate_before[slot]-r.allocate_after[slot]>=expected/4096u)&&absent(id,false);
}
bool content(unsigned u,GLuint id,unsigned extent,unsigned pattern) {
    if(!ck(current[u]==id&&id))return false;
    const bool rgb=extent==512;
    port_xbox_gl1_active(GL_TEXTURE0+u);
    // The pinned native backend unswizzles its actual 4-byte RGB8 backing
    // when queried with base format GL_RGB and stored type UNSIGNED_BYTE.
    glFinish();glGetTexImage(GL_TEXTURE_2D,0,rgb?GL_RGB:GL_RGBA,GL_UNSIGNED_BYTE,readback);
    if(!gck(true))return false;
    ++r.reads;
    for(unsigned p=0;p<extent*extent;++p)for(unsigned c=0;c<4;++c) {
        unsigned char want=value(pattern,p,c<3&&!rgb?2-c:c);
        if(readback[p*4+c]!=want)++r.mismatches;
        ++r.bytes;
    }
    return ck(!r.mismatches);
}
bool source_free(GLuint id,unsigned extent) {
    if(!ck(r.frees<4))return false;
    unsigned slot=r.frees;
    ++r.query_checks;r.release_bytes[slot]=duke_pbgl_owner_physical(id);
    if(!gck(r.release_bytes[slot]==extent*extent*4u))return false;
    r.release_before[slot]=port_xbox_gl1_free_pages();
    // Exact game source hw_free order: actual completion/delete (adapter),
    // then clear and explicitly unbind every current unit holding this name.
    port_xbox_gl1_delete(1,&id);
    for(unsigned u=0;u<4;++u)if(current[u]==id)bind(u,0);
    r.release_after[slot]=port_xbox_gl1_free_pages();
    if(r.release_after[slot]>=r.release_before[slot])
        r.release_pages[slot]=r.release_after[slot]-r.release_before[slot];
    ++r.frees;
    return gck(!glIsTexture(id))&&owner(id,0)&&absent(id,true)&&
        ck(r.release_pages[slot]>=r.release_bytes[slot]/4096u);
}
bool run() {
    r.before=port_xbox_gl1_free_pages();
    if(!ck(port_xbox_system_start())||!ck(port_xbox_gl1_open(640,480)))return false;
    port_xbox_gl1_reset_clients();r.opened=port_xbox_gl1_free_pages();
    if(!absent(0,false)||!absent(1,true)||!absent(4096,false))return false;
    GLuint a[2]={};glGenTextures(2,a);
    r.ids[0]=a[0];r.ids[1]=a[1];
    if(!gck(a[0]&&a[1]&&a[0]!=a[1])||!owner(a[0],0)||!owner(a[1],0)||!absent(a[0],false)||!absent(a[1],false))return false;
    if(!upload(0,a[0],512,1))return false;
    bind(1,a[0]);
    if(!upload(2,a[1],64,2))return false;
    bind(3,a[1]);
    if(!content(0,a[0],512,1)||!content(1,a[0],512,1)||
       !content(2,a[1],64,2)||!content(3,a[1],64,2))return false;
    if(!source_free(a[0],512)||!unbound(0)||!unbound(1)||
       !content(2,a[1],64,2)||!content(3,a[1],64,2))return false;
    GLuint c=0;glGenTextures(1,&c);r.ids[2]=c;
    if(!gck(c==a[0])||!owner(c,0)||!absent(c,false)||!upload(0,c,512,3)||
       !content(0,c,512,3)||!unbound(1)||
       !content(2,a[1],64,2)||!content(3,a[1],64,2))return false;
    bind(1,c);
    if(!content(1,c,512,3)||!source_free(a[1],64)||
       !unbound(2)||!unbound(3)||!content(0,c,512,3)||!content(1,c,512,3))return false;
    GLuint d=0;glGenTextures(1,&d);r.ids[3]=d;
    if(!gck(d==a[1])||!owner(d,0)||!absent(d,false)||!upload(3,d,128,4)||
       !content(3,d,128,4)||!unbound(2))return false;
    bind(2,d);
    if(!content(2,d,128,4)||!content(0,c,512,3)||!content(1,c,512,3))return false;
    if(!source_free(c,512)||!source_free(d,128))return false;
    for(unsigned u=0;u<4;++u)if(!unbound(u))return false;
    r.deleted=port_xbox_gl1_free_pages();port_xbox_gl1_release_clients();
    port_xbox_gl1_close();r.closed=port_xbox_gl1_free_pages();
    return ck(!port_xbox_gl1_live())&&absent(c,false)&&absent(d,false);
}
}
int main() {
    __atomic_store_n(&r.sequence,1,__ATOMIC_SEQ_CST);
    bool ok=run();
    if(!ok&&port_xbox_gl1_live()){port_xbox_gl1_release_clients();port_xbox_gl1_close();}
    r.status=ok?1:2;
    __atomic_store_n(&r.sequence,2,__ATOMIC_RELEASE);
    debugPrint("PBGL source-style rebind %s; checks %u, bytes %u, hold %u\n",
               ok?"PASS":"held",r.checks,r.bytes,r.hold);
    for(;;)Sleep(1000);
}
