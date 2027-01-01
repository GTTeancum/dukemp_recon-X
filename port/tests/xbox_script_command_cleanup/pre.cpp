// Corrected-only positive lifecycle fixture; node/payload allocation hooks are local.
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stddef.h>
#ifdef NXDK
#include <windows.h>
#endif
#ifndef NXDK
enum room_type_t { fixture_unused_room_type };
#endif
#define P3_API
#include "p3/p3_list.h"
class vec3_t { public: float data[3]; };
typedef unsigned int skmod_control_t;
static unsigned checks,cases,alloc_payload,free_payload,alloc_node,free_node,prior,cleanup;
extern "C" { volatile uint32_t script_cleanup_receipt[12]={
0x454b5544u,0x4d445343u,1,48,0,0,0,0,0,0,0,0}; }
static void expect(bool ok,int line) {
 ++checks;
 if(!ok) {
   script_cleanup_receipt[4]=2;script_cleanup_receipt[5]=checks;
   script_cleanup_receipt[11]=(unsigned)line;
#ifdef NXDK
   for(;;) Sleep(1000);
#else
   fprintf(stderr,"HOLD check %u line %d\n",checks,line);abort();
#endif
 }
}
#define CK(x) expect(!!(x),__LINE__)
enum { Max=12 };
static void *payloads[Max+1],*nodes[Max+1];
static unsigned pending_payload,pending_node;
struct Event { unsigned kind,id; };
static Event events[2*Max];
static unsigned event_n;
static void record(unsigned k,unsigned id) {
 CK(event_n<2*Max);events[event_n].kind=k;events[event_n++].id=id;
}
bmem_manager::bmem_manager():f_block(0),f_free_item(0),str_size(0),str_anum(0){}
bmem_manager::~bmem_manager(){}
void *bmem_manager::alloc_bm_block(){CK(false);return 0;}
void bmem_manager::free_bm_block(void*){CK(false);}
void *bmem_manager::alloc() {
 unsigned id=pending_node;CK(id&&id<=Max&&!nodes[id]);pending_node=0;
 void *p=malloc(sizeof(vptrlist_t::node_t));CK(p);nodes[id]=p;++alloc_node;return p;
}
void bmem_manager::free(void *p) {
 unsigned id=1;while(id<=Max&&nodes[id]!=p)++id;CK(p&&id<=Max&&payloads[id]);
 nodes[id]=0;++free_node;record('F',id);::free(p);
}
