// Synthetic PML list fixture: exact generated source lookup/lifecycle follows.
// No real game data, font content, renderer, guest access, or new ownership.
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <assert.h>
extern "C" unsigned long GetCurrentThreadId(void){return 28;}
static unsigned checks=0;
static void ck(bool v){++checks;if(!v){fprintf(stderr,"HOLD %u\n",checks);abort();}}
enum {USER_SHADER=1,USER_FONT=2,PML_FONTS=64};
static unsigned allocated,freed,fixes,unfixes,flushed,name_checks,buffer_count;
static unsigned retire_order[2048],flush_order[2048];
struct font_data_t{unsigned id;void flush(){ck(flushed<2048);flush_order[flushed++]=id;}};
struct c_item_t{unsigned id,size,refs;int kind;void *user_p;font_data_t font;};
static c_item_t owners[2048];
static c_item_t *mm_precache(const char *){
 ck(allocated<2048);c_item_t &o=owners[allocated];o.id=++allocated;o.size=1;o.refs=1;
 o.kind=o.id%3u?USER_SHADER:USER_FONT;o.user_p=&o.kind;o.font.id=o.id;return &o;
}
static void ci_dec_refs(c_item_t *p){ck(p&&p->refs==1&&freed<2048);p->refs=0;retire_order[freed++]=p->id;}
static void *ci_get_mem_fix(c_item_t *p){ck(p&&p->refs==1&&p->kind==USER_FONT);++fixes;return &p->font;}
static void ci_unfix(c_item_t *p){ck(p&&p->refs==1&&p->kind==USER_FONT);++unfixes;}
static int _stricmp(const char *a,const char*b){++name_checks;return strcasecmp(a,b);}
static char *v_stpncpy(char*d,const char*s,unsigned n){while(n&&*s){*d++=*s++;--n;}return d;}
#define PML_COPY(dst,src) (*v_stpncpy(dst,src,sizeof(dst)-1)=0)
struct pml_res_t {char name[64];unsigned short hash;c_item_t *item;};
struct bmem_manager {};
struct vdatalist_t{
 struct node_t{pml_res_t p;node_t*next;bool used;};
 node_t nodes[64];node_t*head,*tail;unsigned count;
 void init_mm(unsigned n,unsigned cap,bmem_manager*){ck(n==sizeof(pml_res_t)&&cap==64&&!count);head=tail=0;memset(nodes,0,sizeof(nodes));}
 node_t*get_first(){return head;}
 node_t*get_next(node_t*n){return n->next;}
 unsigned get_count(){return count;}
 static void*get_data(node_t*n){return &n->p;}
 node_t*append(){ck(count<64);unsigned i=0;while(i<64&&nodes[i].used)++i;ck(i<64);
  node_t*n=&nodes[i];*n={};n->used=true;if(tail)tail->next=n;else head=n;tail=n;++count;return n;}
 void remove_first(){ck(head&&count);node_t*n=head;head=n->next;if(!head)tail=0;--count;n->used=false;n->next=0;}
};
struct pml_buffer_t {explicit pml_buffer_t(unsigned n){ck(n==0x22000);++buffer_count;}~pml_buffer_t(){ck(buffer_count==1);--buffer_count;}void reset(){}};
static pml_buffer_t *buffer;static vdatalist_t ui_item_list;static bmem_manager pml_resources_mm;
static float pml_screen_w,ref_height,pml_pen_x,pml_pen_y;static struct{bool on;}scissor;static void pml_reset(){}
