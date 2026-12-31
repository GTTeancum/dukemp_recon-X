#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#ifdef NXDK
#include <windows.h>
#endif
#define P3_API
#include "p3/p3_list.h"
static unsigned checks,live,events,cases;
extern "C" { volatile uint32_t projectile_unlink_receipt[10]={0x454b5544,0x4b4c4e55,1,40,0,0,0,0,0,0}; }
static void ck(bool ok,unsigned line){++checks;if(!ok){projectile_unlink_receipt[4]=2;projectile_unlink_receipt[5]=checks;projectile_unlink_receipt[9]=line;
#ifdef NXDK
for(;;)Sleep(1000);
#else
abort();
#endif
}}
#define CK(x) ck(!!(x),__LINE__)
class actor_proj_damage_e;
struct fixture_list { vptrlist_t list; bmem_manager mm; vptrlist_t::node_t *pos;
 fixture_list():list(&mm),pos(0){} };
class actor_base_e { public: fixture_list projectiles;
 void add_fired_projectile(actor_proj_damage_e*);void remove_fired_projectile(actor_proj_damage_e*);
 bool has_fired_projectile(actor_proj_damage_e*);void clear_projectile_shooters(); };
class actor_weapon_e { public: fixture_list projectiles;
 void track_projectile(actor_proj_damage_e*);void untrack_projectile(actor_proj_damage_e*);
 bool has_projectile(actor_proj_damage_e*);void unlink_projectiles(); };
class actor_proj_damage_e { public:actor_weapon_e *weapon;actor_base_e *shooter;unsigned id;
 actor_proj_damage_e():weapon(0),shooter(0),id(0){}~actor_proj_damage_e();
 void set_launch_weapon(actor_weapon_e*);void set_shooter(actor_base_e*); };
struct Node {void *p;bmem_manager*owner;};static Node nodes[128];
static bmem_manager *expected_owner;static unsigned expected_ids[32],e_count,e_pos;
bmem_manager::bmem_manager():f_block(0),f_free_item(0),str_size(0),str_anum(0){}
bmem_manager::~bmem_manager(){}
void *bmem_manager::alloc_bm_block(){CK(false);return 0;}
void bmem_manager::free_bm_block(void*){CK(false);}
void *bmem_manager::alloc(){unsigned i=0;while(i<128&&nodes[i].p)++i;CK(i<128);void*p=malloc(sizeof(vptrlist_t::node_t));CK(p);nodes[i].p=p;nodes[i].owner=this;++live;return p;}
void bmem_manager::free(void *p){
 unsigned i=0;while(i<128&&nodes[i].p!=p)++i;CK(p&&i<128&&nodes[i].owner==this&&live);
 if(expected_owner){CK(expected_owner==this&&e_pos<e_count);CK(static_cast<actor_proj_damage_e*>(((vptrlist_t::node_t*)p)->ptr)->id==expected_ids[e_pos++]);++events;}
 nodes[i].p=0;nodes[i].owner=0;--live;::free(p);
}
