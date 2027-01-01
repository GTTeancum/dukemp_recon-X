
static const char *const names[]={"root","Root","joint","Joint","mid","end","z","z0","z1","bone","b","bb","bbC","x","X",""};
static const char *const queries[]={"root","Root","joint","Joint","mid","end","z","z0","z1","bone","b","bb","bbC","x","X","","none","ROOT","bo","boN","other"};
static void init(skeleton &s,unsigned seed,unsigned owner){
 s.count=1+(seed*11+owner*7)%64;
 for(unsigned i=0;i<s.count;++i){
  s.data[i].Name.text=names[(seed*13+i*5+owner*3)%16];
  s.data[i].Rest.x=0x12345678u+1009u*seed+257u*owner+17u*i;
 }
}
static void verify_source(const skeleton &s,unsigned seed,unsigned owner){
 ck(s.count==1+(seed*11+owner*7)%64);
 for(unsigned i=0;i<s.count;++i){
  ck(s.data[i].Name.text==names[(seed*13+i*5+owner*3)%16]);
  ck(s.data[i].Rest.x==0x12345678u+1009u*seed+257u*owner+17u*i);
 }
}
static bone *expect(skeleton &s,const string &q,uint64_t &comparisons){
 for(unsigned i=0;i<s.count;++i){++comparisons;if(strcmp(s.data[i].Name.text,q.text)==0)return s.data+i;}
 return s.data+s.count;
}
static void one(unsigned seed,unsigned mode,unsigned n){
 skeleton a,b,c;init(a,seed,0);init(b,seed,1);init(c,seed,2);
 skeleton &f=a,&t=(mode==1||mode==4)?a:b,&o=(mode==2||mode==4)?a:(mode==3?t:c);
 const unsigned unique=(&f==&t?1u:2u)+(&o==&f||&o==&t?0u:1u);
 string q[64];
 for(unsigned i=0;i<n;++i)q[i].text=queries[(seed*3+i*7)%21];
 bone_binding base,fast;
 find_calls=compare_calls=inverse_calls=multiply_calls=trace=0;
 ck(base.BuildBase(f,t,o,n,q)==0);
 uint64_t b_find=find_calls,b_cmp=compare_calls,b_inverse=inverse_calls,b_multiply=multiply_calls,b_trace=trace;
 find_calls=compare_calls=inverse_calls=multiply_calls=trace=0;
 ck(fast.BuildFast(f,t,o,n,q)==0);
 ck(b_find==3ull*n&&find_calls==(uint64_t)unique*n);
 ck(inverse_calls==b_inverse&&multiply_calls==b_multiply&&trace==b_trace);
 ck(base.Offsets.GetCount()==n&&fast.Offsets.GetCount()==n&&base.Bones.GetCount()==n&&fast.Bones.GetCount()==n);
 uint64_t expected_base_cmp=0,expected_fast_cmp=0,expected_math=0;
 for(unsigned i=0;i<n;++i){
  uint64_t fcmp=0,tcmp=0,ocmp=0;
  bone *fb=expect(f,q[i],fcmp),*tb=expect(t,q[i],tcmp),*ob=expect(o,q[i],ocmp);
  expected_base_cmp+=fcmp+tcmp+ocmp;
  expected_fast_cmp+=fcmp+(&f!=&t?tcmp:0)+(&o!=&f&&&o!=&t?ocmp:0);
  uint32 want=0x13579bdfu;
  if(fb!=f.GetEndBone()&&tb!=t.GetEndBone()){
   ++expected_math;want=tb->Rest.x*33u-fb->Rest.x;
  }
  if(ob==o.GetEndBone())ob=0;
  ck(base.Bones[i]==ob&&fast.Bones[i]==ob);
  ck(base.Offsets[i].x==want&&fast.Offsets[i].x==want);
 }
 ck(b_cmp==expected_base_cmp&&compare_calls==expected_fast_cmp);
 ck(b_inverse==expected_math&&b_multiply==expected_math);
 total_base_find+=b_find;total_fast_find+=find_calls;
 total_base_cmp+=b_cmp;total_fast_cmp+=compare_calls;
 verify_source(a,seed,0);verify_source(b,seed,1);verify_source(c,seed,2);
 ++cases;
}
int main(){
 for(unsigned seed=0;seed<96;++seed)for(unsigned mode=0;mode<5;++mode){
  one(seed,mode,0);one(seed,mode,1+(seed*7+mode*11)%64);
 }
 ck(cases==960&&total_fast_find<total_base_find&&total_fast_cmp<total_base_cmp);
 printf("PASS %u checks %u cases finds %llu/%llu compares %llu/%llu\n",checks,cases,
 (unsigned long long)total_base_find,(unsigned long long)total_fast_find,
 (unsigned long long)total_base_cmp,(unsigned long long)total_fast_cmp);
 return 0;
}
