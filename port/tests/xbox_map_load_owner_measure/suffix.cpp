struct expected_t {
    uint32_t begins,finals,releases,without,active,active_final,active_bytes,
        peak_active,peak_bytes,max_input,max_output,max_pair,max_live_plus_final;
    uint64_t input,output,released;
};
static expected_t expected[4];
static uint32_t active,active_bytes,peak_count,peak_bytes,max_pair,max_total_overlap,events;
static uint64_t checks,allocs,frees;
static void ck(bool v){++checks;if(!v){printf("HOLD check=%llu event=%u\n",(unsigned long long)checks,events);exit(2);}}
static uint32_t maximum(uint32_t a,uint32_t b){return a>b?a:b;}
static void inspect(unsigned kind,unsigned phase){
 const volatile map_load_receipt_t &r=duke_map_load_owner_receipt;
 ck(r.magic[0]==0x454b5544u&&r.magic[1]==0x444c504du&&r.magic[2]==0x314c4758u&&r.magic[3]==0x54504352u);
 ck(r.version==1&&r.size==380&&r.sequence==2u*events&&r.status==1&&r.invalid==0&&r.owner_thread==28&&r.events==events&&r.kind==kind&&r.phase==phase&&!map_load_busy);
 ck(r.active==active&&r.active_bytes==active_bytes&&r.peak_active==peak_count&&r.peak_active_bytes==peak_bytes&&r.max_pair==max_pair&&r.max_input_plus_output==max_total_overlap);
 for(unsigned i=0;i<4;++i){
    const expected_t&e=expected[i];const volatile map_load_cohort_t&c=r.cohort[i];
    ck(c.begins==e.begins);ck(c.finals==e.finals);ck(c.releases==e.releases);ck(c.without_final==e.without);
    ck(c.active==e.active);ck(c.active_final==e.active_final);ck(c.active_bytes==e.active_bytes);
    ck(c.peak_active==e.peak_active);ck(c.peak_active_bytes==e.peak_bytes);
    ck(c.max_input==e.max_input);ck(c.max_output==e.max_output);ck(c.max_pair==e.max_pair);
    ck(c.max_input_plus_output==e.max_live_plus_final);
    ck(c.input_lo==(uint32_t)e.input&&c.input_hi==(uint32_t)(e.input>>32));
    ck(c.output_lo==(uint32_t)e.output&&c.output_hi==(uint32_t)(e.output>>32));
    ck(c.release_lo==(uint32_t)e.released&&c.release_hi==(uint32_t)(e.released>>32));
 }
}
struct owner_t {map_load_scope_t scope; unsigned char *in,*out; uint32_t size,final_size,kind;};
static void begin(owner_t &o,unsigned kind,uint32_t n){
 ck(!o.in&&!o.out&&!o.scope.bytes&&!o.scope.final&&n>1);
 o.in=(unsigned char*)malloc(n);ck(o.in!=0);++allocs;
 o.size=n;o.kind=kind;o.in[0]=0xa7;o.in[n-1]=0x53;
 map_load_note(o.scope,kind,1,n);
 ck(o.scope.bytes==n&&o.scope.kind==kind&&o.scope.final==0);
 expected_t&e=expected[kind];++e.begins;++e.active;e.active_bytes+=n;e.input+=n;
 ++active;active_bytes+=n;e.peak_active=maximum(e.peak_active,e.active);e.peak_bytes=maximum(e.peak_bytes,e.active_bytes);
 peak_count=maximum(peak_count,active);peak_bytes=maximum(peak_bytes,active_bytes);e.max_input=maximum(e.max_input,n);
 ++events;inspect(kind,1);
}
static void finish(owner_t&o,uint32_t n){
 ck(o.in&&!o.out&&!o.scope.final&&n>1&&o.in[0]==0xa7&&o.in[o.size-1]==0x53);
 o.out=(unsigned char*)malloc(n);ck(o.out!=0);++allocs;o.final_size=n;
 o.out[0]=0x3c;o.out[n-1]=0xc3;
 map_load_note(o.scope,o.kind,2,n);
 ck(o.scope.final==1&&o.scope.bytes==o.size);
 expected_t&e=expected[o.kind];++e.finals;++e.active_final;e.output+=n;
 const uint32_t pair=o.size+n; e.max_output=maximum(e.max_output,n);e.max_pair=maximum(e.max_pair,pair);
 e.max_live_plus_final=maximum(e.max_live_plus_final,e.active_bytes+n);
 max_pair=maximum(max_pair,pair);max_total_overlap=maximum(max_total_overlap,active_bytes+n);
 ++events;inspect(o.kind,2);
}
static void end(owner_t&o){
 ck(o.in&&o.scope.bytes==o.size&&o.in[0]==0xa7&&o.in[o.size-1]==0x53);
 bool finalized=o.out!=0;ck(o.scope.final==(uint32_t)finalized);
 free(o.in);o.in=0;++frees;
 map_load_note(o.scope,o.kind,3,0);ck(!o.scope.bytes&&!o.scope.final);
 expected_t&e=expected[o.kind];++e.releases;--e.active;--active;
 e.active_bytes-=o.size;active_bytes-=o.size;e.released+=o.size;
 if(finalized)--e.active_final;else ++e.without;
 ++events;inspect(o.kind,3);
 // Original final owner remains independent after the scratch ends.
 if(finalized){ck(o.out[0]==0x3c&&o.out[o.final_size-1]==0xc3);free(o.out);o.out=0;++frees;}
}
int main(){
 for(unsigned r=0;r<128;++r){
  owner_t o[4]={};const unsigned depth=1+r%4;
  for(unsigned j=0;j<depth;++j)begin(o[j],(r+j*3)%4,32+(r*131+j*17)%8192);
  for(unsigned j=depth;j>0;--j){owner_t&a=o[j-1];if((r+j)%3)finish(a,24+(r*73+j*41)%12288);end(a);}
 }
 // Repeated ordinary small owner, bounded one live scratch, genuine allocation
 // each time. Cross the cumulative 32-bit traffic limb without large residency.
 for(unsigned i=0;i<16384;++i){owner_t o={};begin(o,0,262145);finish(o,64);end(o);}
 ck(!active&&!active_bytes&&allocs==frees&&expected[0].input>0xffffffffULL&&expected[0].released==expected[0].input);
 for(unsigned i=0;i<4;++i)ck(expected[i].active==0&&expected[i].active_final==0&&expected[i].input==expected[i].released);
 printf("PASS checks=%llu events=%u allocs=%llu frees=%llu peak_inputs=%u peak_bytes=%u max_pair=%u max_overlap=%u limb_hi=%u\n",(unsigned long long)checks,events,(unsigned long long)allocs,(unsigned long long)frees,peak_count,peak_bytes,max_pair,max_total_overlap,(uint32_t)(expected[0].input>>32));
 return 0;
}
