
#if defined(DUKEMP_XBOX_GRANNY_CONTROLLER_BONES_MEASURE) && DUKEMP_XBOX_GRANNY_CONTROLLER_BONES_MEASURE
static uint32_t live[CB_FIELDS],adds[CB_FIELDS],removes[CB_FIELDS],closing[CB_FIELDS],last[CB_FIELDS],
 started,ended,added,removed,closing_count,active,peak_members,peak_usable;
static void oracle(unsigned kind,skeleton *s=0){
 unsigned v[CB_FIELDS]={};
 if(s){
  v[CB_SKELETONS]=1;v[CB_ARRAYS]=s->Bones.Begin()!=0;v[CB_BONES]=s->Bones.GetCount();
  v[CB_MIN_BYTES]=v[CB_BONES]*sizeof(bone);
  v[CB_USABLE]=v[CB_ARRAYS]?malloc_usable_size(s->Bones.Begin()):0;
  ck(v[CB_USABLE]>=v[CB_MIN_BYTES]);v[CB_SLACK_BOUND]=v[CB_USABLE]-v[CB_MIN_BYTES];
 }
 if(kind==0){++started;active=1;}
 else if(kind==1){++added;for(unsigned i=0;i<CB_FIELDS;++i){adds[i]+=v[i];live[i]+=v[i];}}
 else if(kind==2){++removed;for(unsigned i=0;i<CB_FIELDS;++i){ck(live[i]>=v[i]);removes[i]+=v[i];live[i]-=v[i];}}
 else {++ended;active=0;closing_count+=live[CB_SKELETONS];for(unsigned i=0;i<CB_FIELDS;++i){last[i]=live[i];closing[i]+=live[i];live[i]=0;}}
 if(live[CB_SKELETONS]>peak_members)peak_members=live[CB_SKELETONS];
 if(live[CB_USABLE]>peak_usable)peak_usable=live[CB_USABLE];
}
static void verify(){
 const volatile granny_controller_bones_receipt_t&r=duke_granny_controller_bones_receipt;
 const unsigned events=started+ended+added+removed;
 ck(r.size==196&&r.version==1&&!r.invalid&&!cbo_busy&&r.sequence==2*events&&r.events==events);
 ck(r.thread==(events?28u:0u)&&r.status==(events?(active?1u:2u):0u));
 ck(r.started==started&&r.closing==ended&&r.active==active&&r.added==added&&r.removed==removed&&r.closing_members==closing_count);
 ck(r.peak_members==peak_members&&r.peak_usable==peak_usable);
 for(unsigned i=0;i<CB_FIELDS;++i){ck(r.live.item[i]==live[i]);ck(r.total_added.item[i]==adds[i]);ck(r.total_removed.item[i]==removes[i]);ck(r.total_closing.item[i]==closing[i]);ck(r.last_closing.item[i]==last[i]);}
}
#else
static void oracle(unsigned,skeleton* =0){}
static void verify(){}
#endif
int main(){
 verify();
 unsigned real_added=0,real_removed=0,real_closing=0;
 for(unsigned cycle=0;cycle<64;++cycle){
  const unsigned n=(cycle*13u)%17u;
  {
   controller c;oracle(0);verify();
   skeleton *owned[16]={};
   for(unsigned i=0;i<n;++i){
    owned_pointer<skeleton> s(true,false,new skeleton((cycle*7u+i*11u)%66u));
    owned[i]=s.GetPointer();++real_added;oracle(1,owned[i]);
    ck(c.Add(s)&&!s.IsOwned()&&s.GetPointer()==owned[i]&&c.Skeletons.GetCount()==i+1);verify();
   }
   for(unsigned i=cycle%2;i<n;i+=2){
    ++real_removed;oracle(2,owned[i]);const unsigned previous=destroyed;
    c.RemoveSkeleton(owned[i]);owned[i]=0;ck(destroyed==previous+1);verify();
   }
   real_closing+=c.Skeletons.GetCount();ck(c.Skeletons.GetCount()==live_skeletons);oracle(3);
  }
  ck(!live_skeletons&&created==destroyed);verify();
 }
 ck(real_added==real_removed+real_closing&&created==real_added&&notified==real_removed);
#if defined(DUKEMP_XBOX_GRANNY_CONTROLLER_BONES_MEASURE) && DUKEMP_XBOX_GRANNY_CONTROLLER_BONES_MEASURE
 ck(queries==real_added+real_removed);
#else
 ck(!queries);
#endif
 printf("PASS %llu checks, controllers=64 created=%u removed=%u closing=%u destroyed=%u queries=%u forgotten=%u\n",checks,real_added,real_removed,real_closing,destroyed,queries,forgotten);
}
