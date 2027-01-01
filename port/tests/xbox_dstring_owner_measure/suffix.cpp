struct model_t {dstring_t*s;void*p;uint32_t req,usable,len;};
static dstring_owner_group_t expected_total,expected_bins[4];
static uint32_t expected_events,pending_req,pending_len,last_req,last_use;static void*last_p;static model_t pending_free;
static unsigned bin_for(unsigned req){return req==32?0:req==64?1:req==128?2:3;}
static unsigned rounded(unsigned n){unsigned bytes=n+9;return bytes<=32?32:bytes<=64?64:bytes<=128?128:(bytes+3)&~3u;}
static void peak(dstring_owner_group_t&g){if(g.peak_count<g.live_count)g.peak_count=g.live_count;if(g.peak_requested<g.live_requested)g.peak_requested=g.live_requested;if(g.peak_usable<g.live_usable)g.peak_usable=g.live_usable;if(g.peak_minimum<g.live_minimum)g.peak_minimum=g.live_minimum;}
static void add(dstring_owner_group_t&g,unsigned n,unsigned req,unsigned usable){
 ++g.allocations;++g.live_count;g.live_requested+=req;g.live_usable+=usable;g.live_minimum+=n+9;peak(g);
}
static void remove(dstring_owner_group_t&g,const model_t&m){
 ck(g.live_count&&g.live_requested>=m.req&&g.live_usable>=m.usable&&g.live_minimum>=m.len+9);
 ++g.frees;--g.live_count;g.live_requested-=m.req;g.live_usable-=m.usable;g.live_minimum-=m.len+9;
}
static void length(dstring_owner_group_t&g,unsigned a,unsigned b){if(a==b)return;ck(g.live_minimum>=a+9);++g.length_changes;g.live_minimum=g.live_minimum-a+b;peak(g);}
static void*mem_sys_alloc(unsigned req){
 ck(pending_req==req&&req==rounded(pending_len)&&!last_p);
 void*p=malloc(req);if(!p)abort();unsigned use=malloc_usable_size(p);ck(use>=req);
 add(expected_total,pending_len,req,use);add(expected_bins[bin_for(req)],pending_len,req,use);
 ++expected_events;++allocs;last_p=p;last_req=req;last_use=use;pending_req=0;return p;
}
static void mem_sys_free(void*p){
 ck(p&&p==pending_free.p&&malloc_usable_size(p)==pending_free.usable);
 remove(expected_total,pending_free);remove(expected_bins[bin_for(pending_free.req)],pending_free);
 ++expected_events;++frees;free(p);pending_free.p=0;
}
static void same_group(const volatile dstring_owner_group_t&a,const dstring_owner_group_t&b){
 ck(a.allocations==b.allocations&&a.frees==b.frees&&a.length_changes==b.length_changes);
 ck(a.live_count==b.live_count&&a.live_requested==b.live_requested&&a.live_usable==b.live_usable&&a.live_minimum==b.live_minimum);
 ck(a.peak_count==b.peak_count&&a.peak_requested==b.peak_requested&&a.peak_usable==b.peak_usable&&a.peak_minimum==b.peak_minimum);
}
static void inspect(){
 volatile dstring_owner_receipt_t&r=duke_dstring_owner_receipt;
 ck(r.version==1&&r.size==268&&r.sequence==2*expected_events&&r.events==expected_events&&!r.invalid&&!dstring_owner_busy);
 ck(r.status==(expected_events?1u:0u)&&r.owner_thread==(expected_events?28u:0u));
 ck(!pending_req&&!pending_free.p&&!last_p);
 same_group(r.total,expected_total);for(unsigned j=0;j<4;++j)same_group(r.bins[j],expected_bins[j]);
}
static void prepare(unsigned len,const model_t&m,bool alloc,bool retire){
 ck(!pending_req&&!pending_free.p&&!last_p);
 if(alloc){pending_req=rounded(len);pending_len=len;}if(retire){ck(m.p!=0);pending_free=m;}
}
static void take(model_t&m,unsigned len,bool alloc){
 if(alloc){ck(last_p&&last_req==rounded(len));m.p=last_p;m.req=last_req;m.usable=last_use;m.len=len;last_p=0;}
 else ck(!last_p);
}
static void len_change(model_t&m,unsigned n){
 if(m.p&&m.len!=n){length(expected_total,m.len,n);length(expected_bins[bin_for(m.req)],m.len,n);++expected_events;}
 m.len=n;
}
static void pointer_check(const model_t&m){
 if(m.p)ck(m.s->get_text()==(char*)m.p+8);
 ck(m.s->get_length()==m.len);
}
static void text_gen(char*b,unsigned n,unsigned seed){for(unsigned i=0;i<n;++i)b[i]=(char)('a'+(seed+i*7)%26);b[n]=0;}
static void content(const model_t&m,const char*b){pointer_check(m);ck(!memcmp(m.s->get_text(),b,m.len)&&m.s->get_text()[m.len]==0);}
static void construct(model_t&m,unsigned n,unsigned seed){
 char b[1100];text_gen(b,n,seed);m.p=0;m.req=m.usable=m.len=0;
 prepare(n,m,n!=0,false);
 m.s=(seed&1)?new dstring_t(b,n):new dstring_t(b);
 take(m,n,n!=0);content(m,b);inspect();
}
static void set(model_t&m,unsigned n,unsigned seed){
 char b[1100];text_gen(b,n,seed);
 const bool grow=n+1>(m.p?m.req-8:0),alloc=grow&&n!=0,retire=grow&&m.p;
 prepare(n,m,alloc,retire);
 if(seed&1)m.s->set(b,n);else m.s->set(b);
 if(grow){if(alloc)take(m,n,true);else{ck(!last_p);m.p=0;m.req=m.usable=m.len=0;}}
 else{take(m,n,false);len_change(m,n);}
 content(m,b);inspect();
}
static void edit(model_t&m,unsigned n,unsigned seed){
 char b[1100];text_gen(b,n,seed);
 const bool grow=n+1>(m.p?m.req-8:0),retire=grow&&m.p;
 prepare(n,m,grow,retire);
 char*p=m.s->get_buf(n);
 take(m,n,grow);pointer_check(m);ck(p==m.s->get_text());inspect();
 if(n)memcpy(p,b,n); // actual caller fills the requested writable extent
 unsigned end=n;if((seed&1)&&n)end=n-1;
 if(seed&2){p[end]=0;m.s->rel_buf(-1);}else m.s->rel_buf(end);
 len_change(m,end);b[end]=0;content(m,b);inspect();
}
static void destroy(model_t&m){
 prepare(0,m,false,m.p!=0);delete m.s;m.p=0;m.s=0;m.req=m.len=m.usable=0;inspect();
}
int main(){
 const unsigned sizes[]={0,1,9,22,23,24,25,55,56,57,119,120,121,128,200,1024};
 inspect();
 for(unsigned round=0;round<64;++round){
  model_t m[16]={};
  for(unsigned j=0;j<16;++j)construct(m[j],sizes[(round+j)%16],round+j);
  for(unsigned j=0;j<16;++j){set(m[j],sizes[(round+3*j)%16],round+j);edit(m[j],sizes[(round+7*j+5)%16],round+j);set(m[j],sizes[(round+11*j+2)%16],round+j);edit(m[j],sizes[(round+j+9)%16],round+j);}
  for(unsigned j=16;j>0;--j)destroy(m[j-1]);
  ck(!expected_total.live_count&&!expected_total.live_minimum&&!expected_total.live_requested&&!expected_total.live_usable);
 }
 ck(allocs==frees&&expected_events==expected_total.allocations+expected_total.frees+expected_total.length_changes);
 printf("PASS %u checks %u events %u alloc/free %u length changes\n",checks,expected_events,allocs,expected_total.length_changes);
 for(unsigned j=0;j<4;++j)printf("bin%u allocations%u frees%u changes%u peak owners%u request%u usable%u minimum%u\n",j,expected_bins[j].allocations,expected_bins[j].frees,expected_bins[j].length_changes,expected_bins[j].peak_count,expected_bins[j].peak_requested,expected_bins[j].peak_usable,expected_bins[j].peak_minimum);
}
