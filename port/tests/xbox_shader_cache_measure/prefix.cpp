#include <stdint.h>
#include <stddef.h>
#include <cstdlib>
#include <cstdio>
#include <cstring>
struct c_item_t;struct c_item_ops {void *(*load)(c_item_t*);void(*free)(c_item_t*);void(*hw_load)(c_item_t*);void(*hw_free)(c_item_t*);int hw_type;};
struct memory_manager {enum{SECLEVEL_AR_SIZE=256};c_item_t **citems;unsigned num_citas,ticker;};
struct c_item_t{unsigned flags,index;void *mem_data,*hw_data;memory_manager*manager;c_item_t *parent,*first_child;c_item_ops*ci_ops;void*user_p,*im_data;unsigned size,refs,locked,fixed,hw_refs,atime;char name[64];};
struct sinst_t{int opcode;union{int i;float f;void*p;}arg[8];struct{unsigned char stream,modify;}buf;void*data;};
struct cspass_t {void* context;unsigned layer_count;struct s_t{bool modify;unsigned char uniform;unsigned size;sinst_t*code;unsigned char sid,type;}s[12];};
struct cshader_t{unsigned char modify;unsigned flags,require,pass_count;cspass_t*pass;unsigned gp_count,spkt_hash_mask;};
static void*load(c_item_t*){return nullptr;}static void freeitem(c_item_t*){}static void hwload(c_item_t*){}static void hwfree(c_item_t*){}
static auto rend_hw_shd_load=hwload;static auto rend_hw_shd_free=hwfree;static c_item_ops ops={load,freeitem,hwload,hwfree,0},other={load,freeitem,hwload,hwfree,1};static unsigned tag;
struct port_xbox_memory_t{unsigned total_pages,available_pages,page_bytes;};
static unsigned available=2048;
bool port_xbox_memory_info(port_xbox_memory_t*p){*p={16384,available,4096};return true;}
struct allocation{void*base;size_t size;};static allocation reg[16];static unsigned nr,checks;
static void ck(bool v){++checks;if(!v){fprintf(stderr,"HOLD %u\n",checks);abort();}}
size_t port_block_size(void*p){for(unsigned i=0;i<nr;++i)if(reg[i].base==p)return reg[i].size;return 0;}
