
static unsigned owner(c_item_t &i,unsigned n,unsigned codes){
 unsigned req=sizeof(cshader_t)+codes*sizeof(sinst_t)+n*sizeof(cspass_t),usable=(req+63u)&~63u;
 auto*s=(cshader_t*)calloc(1,usable);ck(s!=nullptr&&nr<16);reg[nr++]={s,usable};
 s->pass_count=n;s->pass=(cspass_t*)((char*)s+sizeof(cshader_t)+codes*sizeof(sinst_t));
 i.hw_data=s;i.ci_ops=&ops;i.flags=0x14du;i.user_p=&tag;i.mem_data=&tag;i.size=8;sc_loaded(&i,req);return req;
}
static void retire(c_item_t&i){auto e=sc_prepare_free(&i);ck(e.valid);for(unsigned n=0;n<nr;++n)if(reg[n].base==i.hw_data){reg[n].base=nullptr;break;}free(i.hw_data);i.hw_data=nullptr;i.flags&=~0x104u;sc_freed(e);}
static shader_cache_measure_t snap(){shader_cache_measure_t q={};q.reason=sc_scan(q);return q;}
int main(){
 memory_manager m={};c_item_t slab[256]={};c_item_t*tab[]={slab};m.citems=tab;m.num_citas=1;m.ticker=100;
 for(unsigned i=0;i<256;++i){slab[i].manager=&m;slab[i].index=i;}
 ck(snap().reason==0);
 unsigned a=owner(slab[0],0,0),b=owner(slab[1],1,9),c=owner(slab[2],8,8*12*16),d=owner(slab[3],3,44),e=owner(slab[4],1,12);
 slab[1].refs=1;slab[2].fixed=1;slab[3].atime=m.ticker;
 auto q=snap();ck(q.reason==0&&q.observed==5&&sc_live==5&&sc_allocs==5&&q.observed_requested==a+b+c+d+e&&sc_req==q.observed_requested&&sc_usable==q.observed_usable);
 ck(q.strict_count==2&&q.strict_requested==a+e&&q.referenced_count==1&&q.referenced_usable==port_block_size(slab[1].hw_data));
 sc_extent ex={};ck(sc_layout(&slab[4],ex)&&ex.requested==e);
 auto*s=(cshader_t*)slab[4].hw_data;auto*pass=s->pass;
 // No instruction contents are queried. Allocation request is the reserved
 // code area before the pass table, even with zero final code sizes.
 ck(ex.requested==sizeof(cshader_t)+12*sizeof(sinst_t)+sizeof(cspass_t));
 slab[4].ci_ops=&other;ck(snap().reason==8);slab[4].ci_ops=&ops;
 s->pass=(cspass_t*)((char*)s+sizeof(cshader_t)+1);ck(!sc_layout(&slab[4],ex));s->pass=pass;
 s->pass_count=9;ck(!sc_layout(&slab[4],ex));s->pass_count=1;
 sc_sample();ck(duke_xbox_shader_cache_receipt.status==1&&duke_xbox_shader_cache_receipt.sequence==2);
 available=64;for(unsigned i=0;i<7;++i)sc_sample();ck(duke_xbox_shader_cache_receipt.sequence==4);
 retire(slab[0]);ck(sc_live==4&&sc_frees==1&&snap().strict_count==1&&snap().reason==0);
 retire(slab[1]);retire(slab[2]);retire(slab[3]);retire(slab[4]);ck(!sc_live&&!sc_req&&!sc_usable&&sc_allocs==sc_frees&&snap().reason==0);
 unsigned r=owner(slab[2],1,2);ck(sc_live==1&&sc_req==r&&snap().reason==0);retire(slab[2]);ck(sc_allocs==6&&sc_frees==6&&!sc_manager&&!sc_tag);
 printf("PASS shader-cache %u checks; exact observer, synthetic metadata only\n",checks);
}
