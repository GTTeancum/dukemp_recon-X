#!/usr/bin/env python3
"""Add one optional stage lifetime to the exact qualified small texture page registry."""
import hashlib,pathlib,sys
if len(sys.argv)!=3:raise SystemExit("usage: prepare_xbox_pbgl_shared_stage.py EXACT_SLAB_C NEW_C")
s=pathlib.Path(sys.argv[1]).read_text()
assert hashlib.sha256(s.encode()).hexdigest()=="78569ac350171f9c6b04429c700af4a9addd4943a18bff20d389359e2484b9df"
def once(a,b):
 global s
 assert s.count(a)==1,(a,s.count(a))
 s=s.replace(a,b,1)
once("static unsigned small_enabled;","""static unsigned small_enabled;
enum { STAGE_NAME=65535, STAGE_SLOT_NONE=16 };
static unsigned stage_page=SMALL_PAGES,stage_slot=STAGE_SLOT_NONE;
""")
once("for(unsigned k=0;k<16;++k)if(((p->used>>k)&1u)!=(p->names[k]!=0)||p->names[k]>4096u)return 0;",
"""for(unsigned k=0;k<16;++k){
  unsigned name=p->names[k];
  if(((p->used>>k)&1u)!=(name!=0))return 0;
  if(name>4096u&&(name!=STAGE_NAME||stage_page>=SMALL_PAGES||p!=&small_pages[stage_page]||k!=stage_slot))return 0;
  if(stage_page<SMALL_PAGES&&p==&small_pages[stage_page]&&k==stage_slot&&name!=STAGE_NAME)return 0;
 }""")
once("static int small_empty(void){","static int small_empty(void){if(stage_page!=SMALL_PAGES||stage_slot!=STAGE_SLOT_NONE)return 0;")
once("uint32_t duke_pbgl_owner_storage(GLuint id,uint32_t out[6]){",
"""/* A serial, fenced vertex-stage borrower never creates a page. Only the
 * existing texture allocation owner may create one. Source name identities
 * are unchanged and last-owner accounting includes the borrowed slot. */
void *duke_pbgl_stage_borrow(uint32_t bytes) {
 if(!small_enabled||!textures||!bytes||bytes>2048u||stage_page!=SMALL_PAGES||stage_slot!=STAGE_SLOT_NONE)return NULL;
 for(unsigned cls=0;cls<4;++cls){
  unsigned z=256u<<cls;if(bytes>z)continue;unsigned n=4096u/z;
  for(unsigned j=0;j<SMALL_PAGES;++j){
   struct small_page*p=&small_pages[j];if(!small_page_valid(p))abort();
   if(!p->base||p->cls!=cls||small_count(p->used)>=n)continue;
   for(unsigned k=0;k<n;++k)if(!(p->used&(1u<<k))){
    if(p->names[k]||known_allocation_size(p->base,4096u)!=4096u)abort();
    stage_page=j;stage_slot=k;p->used|=(uint16_t)(1u<<k);p->names[k]=STAGE_NAME;
    if(!small_page_valid(p))abort();return p->base+k*z;
   }
  }
 }
 return NULL;
}
int duke_pbgl_stage_borrow_info(const void *ptr,uint32_t out[3]) {
 if(!ptr||!out||stage_page>=SMALL_PAGES||stage_slot>=16)return 0;
 struct small_page*p=&small_pages[stage_page];
 if(!small_page_valid(p)||!p->base||p->names[stage_slot]!=STAGE_NAME)return 0;
 unsigned z=256u<<p->cls;
 if(ptr!=p->base+stage_slot*z||known_allocation_size(p->base,4096u)!=4096u)return 0;
 out[0]=z;out[1]=4096u;out[2]=small_count(p->used)==1?4096u:0u;return 1;
}
int duke_pbgl_stage_borrow_release(const void *ptr) {
 uint32_t info[3];if(!duke_pbgl_stage_borrow_info(ptr,info))return 0;
 glFinish();struct small_page*p=&small_pages[stage_page];unsigned k=stage_slot;
 p->names[k]=0;p->used&=(uint16_t)~(1u<<k);stage_page=SMALL_PAGES;stage_slot=STAGE_SLOT_NONE;
 if(!p->used){pbgl_mem_free(p->base);memset(p,0,sizeof(*p));}
 if(!small_page_valid(p))abort();return 1;
}
uint32_t duke_pbgl_owner_storage(GLuint id,uint32_t out[6]){""")
with pathlib.Path(sys.argv[2]).open("x") as f:f.write(s)
print("shared stage source SHA256",hashlib.sha256(s.encode()).hexdigest())
