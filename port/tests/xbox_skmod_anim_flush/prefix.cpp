// Detached fixture: original list operations and exact flush body.
// Node allocation and Granny closes are fixture-only mocks.
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef NXDK
#include <windows.h>
#endif
#define P3_API
#include "p3/p3_list.h"
#define SKMOD_API
#ifndef TEST_FIXED
#define TEST_FIXED 0
#endif
extern "C" {
volatile uint32_t skmod_fixture_receipt[12]={
    0x4d534b44u,0x48534c46u,1,48,TEST_FIXED,0,0,0,0,0,0,0
};
}
static unsigned checks,cases,closed,missed,errors;
static void stop() {
#ifdef NXDK
    for(;;) Sleep(1000);
#else
    abort();
#endif
}
static void test(bool ok,unsigned line) {
    ++checks;
    if(!ok) {
        skmod_fixture_receipt[6]=checks;
        skmod_fixture_receipt[11]=line;
        skmod_fixture_receipt[5]=2;
        stop();
    }
}
#define CK(x) test(!!(x),__LINE__)
struct Event { unsigned type,id; };
static Event events[64];
static unsigned event_n;
static bool capture;
static void event(unsigned type,unsigned id) {
    if(!capture)return;
    CK(event_n<64);
    events[event_n++]=(Event){type,id};
}
struct Node { void *p; unsigned id; };
static Node nodes[32];
static unsigned next_id;
static unsigned live;
bmem_manager::bmem_manager():f_block(0),f_free_item(0),str_size(0),str_anum(0){}
bmem_manager::~bmem_manager(){}
void *bmem_manager::alloc_bm_block(){CK(false);return 0;}
void bmem_manager::free_bm_block(void*){CK(false);}
void *bmem_manager::alloc(){
    unsigned i=0;
    while(i<32&&nodes[i].p)++i;
    CK(i<32&&next_id);
    void *p=malloc(sizeof(vptrlist_t::node_t));CK(p);
    nodes[i].p=p;nodes[i].id=next_id;++live;next_id=0;
    return p;
}
void bmem_manager::free(void *p){
    unsigned i=0;
    while(i<32&&nodes[i].p!=p)++i;
    CK(p&&i<32&&nodes[i].id&&live);
    event('F',nodes[i].id);
    nodes[i].p=0;nodes[i].id=0;--live;::free(p);
}
struct granny_model_t { unsigned context; int id; };
struct granny_animation_t { unsigned context; int id; };
static int GrannyCloseModel(granny_model_t g){
    CK(g.context==0x4d4f444cu);event('C',g.id);return 0;
}
static int GrannyCloseAnimation(granny_animation_t g){
    CK(g.context==0x414e494du);
    event('C',g.id);
    if(g.id%3==0){++errors;return 1;} // mock error; original ignores status
    return 0;
}
struct skmod_model_t {
    granny_model_t model;int refs;char **textures;int texture_count;char name[64];
    ~skmod_model_t(){event('D',model.id);}
};
struct skmod_anim_t {
    granny_animation_t anim;int refs;unsigned char hash;char name[64];
    ~skmod_anim_t(){event('D',anim.id);}
};
static vptrlist_t *skmod_models[256],*skmod_anims;
