#include "xbox_source_storage_account.h"
constexpr bool same(const port_xbox_storage_account&a,const port_xbox_storage_account&b){
 for(unsigned k=0;k<4;++k)if(a.seen[k]!=b.seen[k])return false;
 for(unsigned k=0;k<64;++k)if(a.slot_class[k]!=b.slot_class[k]||a.live_slots[k]!=b.live_slots[k]||a.observed_slots[k]!=b.observed_slots[k])return false;
 return a.pages==b.pages&&a.slots==b.slots;
}
constexpr bool charge(const port_xbox_storage_charge&q,unsigned p,unsigned e,unsigned r,unsigned c,unsigned b){return q.physical==p&&q.eligible==e&&q.referenced==r&&q.cold==c&&q.cold_releasable==b;}
constexpr bool bad(port_xbox_storage_account&a,const port_xbox_storage_info&i,unsigned flags){
 auto before=a;port_xbox_storage_charge q={1,2,3,4,5};
 return !port_xbox_storage_plan(a,i,flags,q)&&charge(q,1,2,3,4,5)&&!port_xbox_storage_commit(a,i,flags)&&same(a,before);
}
constexpr bool basic(){
 port_xbox_storage_account a={};port_xbox_storage_charge q={};
 port_xbox_storage_info i={1,0,8192,6000,1,8192};
 if(!port_xbox_storage_plan(a,i,6,q)||!charge(q,8192,0,8192,8192,8192)||!port_xbox_storage_commit(a,i,6)||a.pages||a.slots)return false;
 i.release_bytes=0;if(!bad(a,i,6))return false;i.release_bytes=8192;
 if(!bad(a,i,3)||!bad(a,i,4)||!bad(a,i,8))return false;
 i={2,1,4096,256,16,0};
 for(unsigned k=0;k<16;++k){unsigned f=k==0?1u:k==1?6u:k&1?2u:1u;
  if(!port_xbox_storage_plan(a,i,f,q)||!charge(q,k==0?4096u:0u,k==0?4096u:0u,k==1?4096u:0u,k==1?4096u:0u,0)||!port_xbox_storage_commit(a,i,f))return false;}
 if(a.pages!=1||a.slots!=16||!bad(a,i,1))return false;
 i={2,64,4096,2048,1,4096};if(!port_xbox_storage_plan(a,i,6,q)||!charge(q,4096,0,4096,4096,4096)||!port_xbox_storage_commit(a,i,6))return false;
 if(a.pages!=2||a.slots!=17||!bad(a,i,6))return false;
 i={2,2,4096,512,3,0};if(!port_xbox_storage_commit(a,i,2))return false;
 auto j=i;j.slot_bytes=256;if(!bad(a,j,2))return false;j=i;j.live_slots=4;if(!bad(a,j,2))return false;
 j=i;j.owner_token=0;if(!bad(a,j,2))return false;j.owner_token=65;if(!bad(a,j,2))return false;
 j=i;j.slot_bytes=300;if(!bad(a,j,2))return false;j=i;j.owner_bytes=8192;if(!bad(a,j,2))return false;
 j=i;j.live_slots=0;if(!bad(a,j,2))return false;j.live_slots=9;if(!bad(a,j,2))return false;
 j=i;j.release_bytes=4096;if(!bad(a,j,2))return false;return true;
}
constexpr bool census(bool cold){
 const unsigned counts[4]={30,2,5,5};port_xbox_storage_account a={};unsigned page=0,p=0,e=0,r=0,c=0,b=0;
 for(unsigned cls=0;cls<4;++cls){unsigned left=counts[cls],slot=256u<<cls,capacity=4096u/slot;
  while(left){unsigned n=left<capacity?left:capacity;++page;port_xbox_storage_info i={2,page,4096,slot,n,n==1?4096u:0u};
   for(unsigned j=0;j<n;++j){port_xbox_storage_charge q={};unsigned f=cold?6u:2u;if(!port_xbox_storage_plan(a,i,f,q)||!port_xbox_storage_commit(a,i,f))return false;p+=q.physical;e+=q.eligible;r+=q.referenced;c+=q.cold;b+=q.cold_releasable;}left-=n;}}
 return a.pages==8&&a.slots==42&&p==32768&&e==0&&r==32768&&c==(cold?32768u:0u)&&b==(cold?8192u:0u);
}
static_assert(basic(),"ordinary/shared invalid and duplicate guards");
static_assert(census(false),"R11 class pattern no cold");
static_assert(census(true),"R11 class pattern individually releasable only final slots");
int main(){return basic()&&census(false)&&census(true)?0:1;}
