static uint32_t events,empty,nonempty,records,reqo,useo,reqb,useb,maxn,maxo,maxb;
static void inspect(){
 volatile inactive_binding_receipt_t&r=duke_granny_inactive_binding_receipt;
 ck(r.version==1&&r.size==96&&r.sequence==2*events&&r.events==events&&!r.invalid&&!inactive_binding_busy);
 ck(r.status==(events?1u:0u)&&r.owner_thread==(events?28u:0u));
 ck(r.empty==empty&&r.nonempty==nonempty&&r.rows==2*nonempty&&r.records==records);
 ck(r.offset_requested==reqo&&r.offset_usable==useo&&r.bone_requested==reqb&&r.bone_usable==useb);
 ck(r.largest_count==maxn&&r.largest_offset_usable==maxo&&r.largest_bone_usable==maxb);
 if(events){ck(r.transform_bytes==sizeof(transform)&&r.bone_pointer_bytes==sizeof(bone*));}
}
static void one(unsigned id,unsigned n,unsigned mode){
 bone object[130],other;
 const uint32_t old_alloc=allocated,old_free=freed;
 {
  rst_affector a(object,mode==3);
  a.Binding.Offsets.Allocate(n);if(n)ck(a.Binding.Offsets.Begin()==last_allocation);
  a.Binding.Bones.Allocate(n);if(n)ck(a.Binding.Bones.Begin()==last_allocation);
  for(unsigned i=0;i<n;++i){object[i].value=id+i;a.Binding.Bones[i]=object+i;a.Binding.Offsets[i].Position[0]=float(id+i)*0.125f;}
  const transform*o=a.Binding.Offsets.Begin();bone*const*b=a.Binding.Bones.Begin();
  const uint32_t ao=n?malloc_usable_size(const_cast<transform*>(o)):0,ab=n?malloc_usable_size(const_cast<bone**>(b)):0;
  uint32 c=~0u,mo=~0u,mb=~0u;ck(a.Binding.MeasureOwnedArrays(c,mo,mb)&&c==n&&mo==ao&&mb==ab);
  a.HandleNotify(&other,0);ck(a.Active);
  a.HandleNotify(object,2);ck(a.Active);
  if(mode==0||mode==3)a.HandleNotify(object,0);
  else if(mode==1)a.HandleNotify(object,1);
  else a.HandleNotify(&other,1);
  ck(a.Active==(mode==2));
  if(mode==0){
   ++events;if(n)++nonempty;else ++empty;records+=n;
   reqo+=n*sizeof(transform);reqb+=n*sizeof(bone*);useo+=ao;useb+=ab;
   if(maxn<n)maxn=n;if(maxo<ao)maxo=ao;if(maxb<ab)maxb=ab;
   a.HandleNotify(object,0);ck(!a.Active);
  }
  inspect();
  ck(a.Binding.Offsets.Begin()==o&&a.Binding.Bones.Begin()==b&&a.Binding.Offsets.GetCount()==n&&a.Binding.Bones.GetCount()==n);
  for(unsigned i=0;i<n;++i){ck(a.Binding.Bones[i]==object+i&&object[i].value==id+i);ck(a.Binding.Offsets[i].Position[0]==float(id+i)*0.125f);}
  ck(allocated==old_alloc+(n?2:0)&&freed==old_free);
 }
 ck(!live&&allocated==old_alloc+(n?2:0)&&freed==old_free+(n?2:0));
}
int main(){
 inspect();
 for(unsigned i=0;i<512;++i)one(i,(i*19)%129,i%4);
 ck(events==128&&empty&&nonempty&&reqo); // independent count below
 printf("PASS %u checks %u events %u empty %u nonempty %u records actual alloc/free %u/%u offsets %u/%u bones %u/%u\n",checks,events,empty,nonempty,records,allocated,freed,reqo,useo,reqb,useb);
}
