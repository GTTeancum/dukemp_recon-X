
void anim_set_t::parse(def_obj_t*){} // fixture-only, no content/parser
static bool all_zero(const void *p,size_t n){const unsigned char*s=(const unsigned char*)p;for(size_t i=0;i<n;++i)if(s[i])return false;return true;}
static size_t unit(){return TEST_FIXED?sizeof(anim_group_t):sizeof(anim_desc_t);}
static void check_owner(anim_group_t *p,unsigned cap){size_t bytes=owner_size(p);CK(bytes==cap*unit());CK(bytes>=cap*sizeof(anim_group_t));requested+=bytes;slack+=bytes-cap*sizeof(anim_group_t);}
static void fill(anim_group_t *g,unsigned from,unsigned to,unsigned &token){
 for(unsigned i=from;i<to;++i){CK(all_zero(g+i,sizeof(*g)));CK(token<256);memset(g+i,0x5a,sizeof(*g));g[i].id=(short)i;g[i].sub_id=(short)(-1-(int)i);g[i].count=1;g[i].anims=(anim_desc_t*)mem_sys_alloc(sizeof(anim_desc_t));CK(owner_size(g[i].anims)==sizeof(anim_desc_t));memset(g[i].anims,0,sizeof(anim_desc_t));handles[token].token=token+1;g[i].anims[0].anim=&handles[token++];}
}
static void one(unsigned count){
 anim_set_t a; a.group_capacity=0; // original animation-set objects are static zero-initialized
 CK(!live);unsigned token=0,prior=closes;
 a.load(0,0,count);CK(a.loaded==1&&a.id_count==(int)count);
 check_owner(a.by_id,count);CK(all_zero(a.by_id,owner_size(a.by_id)));
 fill(a.by_id,0,count,token);
 anim_group_t saved[96];
 const unsigned goals[3]={1,33,65};
 for(unsigned i=0;i<3;++i){
  unsigned old=(unsigned)a.group_capacity;
  if(old)memcpy(saved,a.groups,old*sizeof(anim_group_t));
  a.grow_groups(goals[i]);unsigned cap=goals[i]+31;
  CK(a.group_capacity==(int)cap);check_owner(a.groups,cap);
  if(old)CK(!memcmp(saved,a.groups,old*sizeof(anim_group_t)));
  CK(all_zero(a.groups+old,(cap-old)*sizeof(anim_group_t)));
  fill(a.groups,old,cap,token);a.group_count=cap;
  anim_group_t* same=a.groups;a.grow_groups(cap);CK(a.groups==same&&a.group_capacity==(int)cap);
 }
 CK(token==count+96);
 a.unload(1);CK(!a.by_id&&!a.groups&&!a.group_count&&!a.group_capacity&&!a.id_count&&!a.loaded&&!live);CK(closes-prior==token);
 for(unsigned i=0;i<token;++i)CK(handles[i].token==0);
}
int main(){
#ifdef NXDK
 typedef char exact_group[sizeof(anim_group_t)==140?1:-1];typedef char exact_desc[sizeof(anim_desc_t)==168?1:-1];
#endif
 const unsigned counts[]={1,5,31,32,33,63,64,65,127};
 for(unsigned i=0;i<sizeof(counts)/sizeof(counts[0]);++i)one(counts[i]);
 CK(closes==1285&&!live); // sum(counts)=421 + 9*96
 CK(slack==(TEST_FIXED?0:(421+9*(32+64+96))*(sizeof(anim_desc_t)-sizeof(anim_group_t))));
 anim_group_fixture_receipt[6]=checks;anim_group_fixture_receipt[7]=closes;anim_group_fixture_receipt[8]=requested;anim_group_fixture_receipt[9]=slack;anim_group_fixture_receipt[10]=sizeof(anim_group_t);anim_group_fixture_receipt[5]=1;
 printf("anim group fixture PASS %u checks=%u closes=%u requests=%u slack=%u group=%u desc=%u\n",TEST_FIXED,checks,closes,(unsigned)requested,(unsigned)slack,(unsigned)sizeof(anim_group_t),(unsigned)sizeof(anim_desc_t));
#ifdef NXDK
 for(;;)Sleep(1000);
#endif
 return 0;
}
