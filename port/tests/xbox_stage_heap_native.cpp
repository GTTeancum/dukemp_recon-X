// Ordinary regular vertex/color staging. Synthetic; no game/media input.
#include <windows.h>
#include <stdint.h>
#include <string.h>
#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <GL/glext.h>
#include "xbox_system.h"
#include "xbox_pbgl_display.h"
#include "xbox_pbgl_compat.h"
#include "xbox_gl1_resource_receipt.h"
extern "C" int duke_pbgl_small_request(unsigned);
struct growth_t {
    uint32_t magic[4],version,size,sequence,status,first,count,bytes,old_logical,old_capacity,
        free_before,free_released,free_after,current_capacity,allocations;
};
static_assert(sizeof(growth_t)==72,"existing growth receipt");
extern "C" volatile growth_t duke_xbox_stage_growth_receipt;
#if defined(DUKEMP_XBOX_STAGE_HEAP_PRESSURE_TRIM)
struct heap_t {
    uint32_t magic[4],version,size,sequence,attempts,first,count,request_bytes,minimum_pages,
        footprint_before,footprint_after,free_before,free_after,result;
};
static_assert(sizeof(heap_t)==68,"stage heap trim receipt");
extern "C" volatile heap_t duke_xbox_stage_heap_trim_receipt;
#endif
struct receipt_t {
    uint32_t magic[4],version,size,sequence,status,checks,hold,arm;
    uint32_t before,after_small,small_status,small_bytes,small_capacity,small_rgb,
        growth_before,growth_released,growth_after,old_bytes,old_capacity,
        growth_status,growth_bytes,growth_capacity,allocations,large_rgb,gap_rgb,
        after_reuse,reuse_rgb,trim_attempts,trim_sequence,source_checks,release_before,
        release_after,closed;
};
static_assert(sizeof(receipt_t)==144,"stage pressure fixture ABI");
extern "C" {alignas(16) volatile receipt_t duke_stage_heap_native_fixture={
    {0x454b5544,0x48544753,0x314c4758,0x54504352},1,sizeof(receipt_t)
};}
static volatile receipt_t&r=duke_stage_heap_native_fixture;
static bool ck(bool ok){if(!ok){r.hold=r.checks+1;return false;}++r.checks;return true;}
static unsigned pages(){uint32_t p=0;return port_xbox_gl1_query_free_pages(p)?p:UINT32_MAX;}
struct Vertex{float xyz[3];unsigned char rgba[4];};
static_assert(sizeof(Vertex)==16,"packed synthetic input");
static Vertex vertices[264],oracle[264];
static void fill(bool right,unsigned char red,unsigned char green,unsigned char blue){
    const float x=right?360.f:80.f;
    Vertex v[3]={{{x,100.f,0.f},{red,green,blue,255}},
                 {{x+200.f,100.f,0.f},{red,green,blue,255}},
                 {{x+100.f,380.f,0.f},{red,green,blue,255}}};
    for(unsigned i=0;i<264;++i)vertices[i]=v[0];
    memcpy(vertices,v,sizeof(v));memcpy(oracle,vertices,sizeof(vertices));
}
static uint32_t rgb(int x,int y){
    unsigned char p[4]={};port_xbox_gl1_read(x,y,1,1,GL_RGBA,GL_UNSIGNED_BYTE,p);
    return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16);
}
static void clear(){glClearColor(0,0,1,1);glClear(GL_COLOR_BUFFER_BIT);}
static bool immutable(){++r.source_checks;return ck(!memcmp(vertices,oracle,sizeof(vertices)));}
static bool run(){
    if(!ck(port_xbox_system_start()&&duke_pbgl_small_request(1)&&port_xbox_gl1_open(640,480)))return false;
    port_xbox_gl1_reset_clients();
    glViewport(0,0,640,480);glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(0,640,0,480,-1,1);
    glMatrixMode(GL_MODELVIEW);glLoadIdentity();glDisable(GL_DEPTH_TEST);glDisable(GL_CULL_FACE);glDisable(GL_BLEND);
    glDisable(GL_TEXTURE_2D);glDisable(GL_LIGHTING);
    port_xbox_gl1_vertex(3,GL_FLOAT,sizeof(Vertex),vertices[0].xyz);
    port_xbox_gl1_color(4,GL_UNSIGNED_BYTE,sizeof(Vertex),vertices[0].rgba);
    port_xbox_gl1_enable_client(GL_VERTEX_ARRAY);port_xbox_gl1_enable_client(GL_COLOR_ARRAY);
    fill(false,255,0,0);clear();
    r.before=pages();if(!ck(r.before!=UINT32_MAX&&r.before>128u))return false;
    port_xbox_gl1_arrays(GL_TRIANGLES,0,3);
    r.small_rgb=rgb(180,180);r.after_small=pages();
    const auto&g=duke_xbox_stage_growth_receipt;
    r.small_status=g.status;r.small_bytes=g.bytes;r.small_capacity=g.current_capacity;
    if(!ck(r.small_rgb==0xffu&&r.small_status==6&&r.small_bytes==64&&r.small_capacity==256&&
       g.allocations==0&&r.before==r.after_small)||!immutable())return false;
    if(!ck(port_xbox_gl1_present(true)))return false;
    // Real previously used borrowed slot is retired after normal glFinish.
    // Request4224 cannot be served by the <=2048 shared slab; one real
    // dedicated allocation must succeed with ample measured headroom.
    fill(true,0,255,0);clear();
    port_xbox_gl1_arrays(GL_TRIANGLES,0,264);
    r.large_rgb=rgb(460,180);r.gap_rgb=rgb(180,180);
    r.growth_before=g.free_before;r.growth_released=g.free_released;r.growth_after=g.free_after;
    r.old_bytes=g.old_logical;r.old_capacity=g.old_capacity;r.growth_status=g.status;
    r.growth_bytes=g.bytes;r.growth_capacity=g.current_capacity;r.allocations=g.allocations;
    if(!ck(r.large_rgb==0xff00u&&r.gap_rgb==0xff0000u&&r.old_bytes==64&&r.old_capacity==256&&
       r.growth_status==2&&r.growth_bytes==4224&&r.growth_capacity==8192&&r.allocations==1&&
       r.growth_before==r.growth_released&&r.growth_after+2==r.growth_released)||!immutable())return false;
    if(!ck(port_xbox_gl1_present(true)))return false;
    fill(false,255,255,0);clear();
    port_xbox_gl1_arrays(GL_TRIANGLES,0,3);r.reuse_rgb=rgb(180,180);r.after_reuse=pages();
    if(!ck(r.reuse_rgb==0x00ffffu&&duke_xbox_resource_receipt.staging_allocations==1&&
        duke_xbox_resource_receipt.staging_live==4224&&r.after_reuse==r.growth_after)||!immutable())return false;
#if defined(DUKEMP_XBOX_STAGE_HEAP_PRESSURE_TRIM)
    r.trim_attempts=duke_xbox_stage_heap_trim_receipt.attempts;r.trim_sequence=duke_xbox_stage_heap_trim_receipt.sequence;
    if(!ck(!r.trim_attempts&&!r.trim_sequence))return false;
#endif
    r.release_before=pages();port_xbox_gl1_release_clients();r.release_after=pages();
    if(!ck(r.release_after==r.release_before+2&&!duke_xbox_resource_receipt.staging_live))return false;
    port_xbox_gl1_close();r.closed=pages();
    return ck(!port_xbox_gl1_live()&&duke_pbgl_small_request(0)&&r.closed>r.release_after);
}
int main(){
#if defined(DUKEMP_XBOX_STAGE_HEAP_PRESSURE_TRIM)
    r.arm=1;
#endif
    r.status=3;bool ok=run();r.status=ok?1:2;__atomic_store_n(&r.sequence,2,__ATOMIC_RELEASE);
    for(;;)Sleep(1000);
}
