#include <stdint.h>
#include <stddef.h>
#include <cstdlib>
#include <cstdio>
#include <cstring>
enum {CI_MLRU=1,CI_MEM=8,CI_USED=64};
struct c_item_t;
struct c_item_ops {void *(*load)(c_item_t*);void(*free)(c_item_t*);};
struct link {c_item_t*prev,*next;};
struct memory_manager {enum {SECLEVEL_AR_SIZE=256};struct lru_data{c_item_t*first,*last;} mem_lru;c_item_t **citems;unsigned num_citas,ticker;};
struct c_item_t {unsigned flags,index;void *mem_data,*hw_data;memory_manager *manager;c_item_t *parent,*first_child;c_item_ops*ci_ops;void*im_data,*user_p;unsigned size,refs,locked,fixed,hw_refs,atime,name_hash;link m_lru;char name[64];};
struct port_sound_t {const void*file;int size;unsigned voices;bool given_back,retired;};
struct sound_item_t {port_sound_t*sound;};
struct port_xbox_memory_t{unsigned total_pages,available_pages,page_bytes;};
static unsigned pages=511,checks;static void ck(bool x){++checks;if(!x){fprintf(stderr,"HOLD %u\n",checks);abort();}}
bool port_xbox_memory_info(port_xbox_memory_t*m){*m={16384,pages,4096};return true;}
static unsigned events[256],nev;static void ev(unsigned x){ck(nev<256);events[nev++]=x;}
static bool output=true;enum{ORDERS=512};
struct SDL_AtomicInt{int v;};static SDL_AtomicInt written,taken;
static int SDL_GetAtomicInt(SDL_AtomicInt*p){return p->v;}static void SDL_SetAtomicInt(SDL_AtomicInt*p,int v){p->v=v;}
enum order_kind_t{ORDER_FORGET};
struct pending_t{port_sound_t*s;int ticket;};static pending_t queue[ORDERS];
static void order(order_kind_t k,port_sound_t*s,void*,int number=0){ck(k==ORDER_FORGET&&written.v-taken.v<ORDERS);ev(4);queue[written.v++%ORDERS]={s,number};}
class snd_device_t {public:void ci_mem_free(c_item_t *i){ev(5);auto &l=i->manager->mem_lru;auto *n=i->m_lru.prev,*o=i->m_lru.next;if(n)n->m_lru.next=o;else l.first=o;if(o)o->m_lru.prev=n;else l.last=n;i->flags&=~(CI_MEM|CI_MLRU);free(i->mem_data);i->mem_data=nullptr;i->size=0;i->atime=i->manager->ticker;}};
static unsigned source_bytes=4096,source_voices,next_owner;static bool source_wav;static port_sound_t external[64];static unsigned char marker;
class sound_device_t:public snd_device_t {public:port_sound_t*read_sound(const char*){ev(1);auto&s=external[next_owner++];s={source_wav?nullptr:&marker,source_wav?0:(int)source_bytes,source_voices,false,false};return &s;}void*ci_mem_load(c_item_t*);void ci_mem_free(c_item_t*);};
static sound_device_t d;
static void *load_callback(c_item_t*i){return d.ci_mem_load(i);}static void free_callback(c_item_t*i){d.ci_mem_free(i);}
static c_item_ops ops={load_callback,free_callback};static c_item_ops* snd_sys_get_sound_ops(){return &ops;}
static void*ci_alloc_mem(c_item_t*i,unsigned n){ev(2);i->size=n;return i->mem_data=calloc(1,n);}
static void ci_mlru_add(c_item_t*i){ev(3);auto&l=i->manager->mem_lru;i->m_lru={nullptr,l.first};if(l.first)l.first->m_lru.prev=i;else l.last=i;l.first=i;i->flags|=CI_MLRU;}
