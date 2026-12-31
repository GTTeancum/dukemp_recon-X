#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#ifdef NXDK
#include <windows.h>
#endif
#define P3_API
#include "p3/p3_collide.h"
#define mm_memcpy memcpy
class entity_t { public: unsigned token; }; // synthetic identity only
static unsigned checks,cases,adds,live,removes,queries;
extern "C" { volatile uint32_t ladder_payload_receipt[12]={0x454b5544,0x4c444443,1,48,0,0,0,0,0,0,0,0}; }
static void ck(bool ok,unsigned line){++checks;if(!ok){ladder_payload_receipt[4]=2;ladder_payload_receipt[5]=checks;ladder_payload_receipt[11]=line;
#ifdef NXDK
for(;;)Sleep(1000);
#else
abort();
#endif
}}
#define CK(x) ck(!!(x),__LINE__)
struct Owner{void*p;bmem_manager*owner;};static Owner owners[16];
bmem_manager::bmem_manager():f_block(0),f_free_item(0),str_size(0),str_anum(0){}
bmem_manager::~bmem_manager(){}
void bmem_manager::set_pars(unsigned size,int count){CK(size==vdatalist_t::get_node_size(sizeof(colldesc_t))&&count==32);str_size=size;str_anum=count;}
void*bmem_manager::alloc_bm_block(){CK(false);return 0;}
void bmem_manager::free_bm_block(void*){CK(false);}
void*bmem_manager::alloc(){unsigned i=0;while(i<16&&owners[i].p)++i;CK(i<16&&str_size>=sizeof(vdatalist_t::node_t)+sizeof(colldesc_t));void*p=malloc(str_size);CK(p);owners[i].p=p;owners[i].owner=this;++live;return p;}
void bmem_manager::free(void*p){unsigned i=0;while(i<16&&owners[i].p!=p)++i;CK(p&&i<16&&owners[i].owner==this&&live);owners[i].p=0;owners[i].owner=0;--live;++removes;::free(p);}
struct fixture_server{collision_history_t history;};
struct fixture_player{fixture_server*server;};
static vdatalist_t*phys_collide_history(fixture_server*s){return &s->history.list;}
static colldesc_t*first(fixture_player*p){
