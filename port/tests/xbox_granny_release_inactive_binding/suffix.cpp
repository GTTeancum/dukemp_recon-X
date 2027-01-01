 }
static uint32_t removed,early_frees,normal_frees;
static void one(unsigned id,unsigned n,unsigned mode){
 bone object[130],other;
 const uint32_t old_alloc=allocated,old_free=freed,old_affect=affected;
 release_count=0;
 uintptr_t o=0,b=0,ko=0,kb=0;
 const bool deactivate=mode!=2;
 const bool early=DUKEMP_XBOX_GRANNY_RELEASE_INACTIVE_BINDING&&mode==0;
 {
  cas::rst_affector keep(&other,false);
  keep.Binding.Offsets.Allocate(1);keep.Binding.Bones.Allocate(1);
  other.value=id+17;keep.Binding.Offsets[0].Position[0]=float(other.value)*0.125f;keep.Binding.Bones[0]=&other;
  ko=(uintptr_t)keep.Binding.Offsets.Begin();kb=(uintptr_t)keep.Binding.Bones.Begin();
  {
   cas::rst_affector a(object,mode==3);
   a.Binding.Offsets.Allocate(n);a.Binding.Bones.Allocate(n);
   for(unsigned i=0;i<n;++i){object[i].value=id+i;a.Binding.Bones[i]=object+i;a.Binding.Offsets[i].Position[0]=float(id+i)*0.125f;}
   o=(uintptr_t)a.Binding.Offsets.Begin();b=(uintptr_t)a.Binding.Bones.Begin();
   ck((n>0)==(o!=0)&&(n>0)==(b!=0));
   a.SetStartTime(2.0);a.SetSpeed(0.5);a.SetLoopCount(3.0);a.SetPriority(2.5f);
   a.SetStartWeight(0.125f);a.SetWeight(0.625f);a.SetEndWeight(0.25f);a.SetEaseIn(0.5);a.SetEaseOut(0.75);
   ck(a.IsActive(2.0));a.Advance(2.0,3.0);ck(affected==old_affect+1);
   const real64 last=a.GetLastTime(),total=a.GetTotalDuration(),finish=a.GetEndTime();
   a.HandleNotify(&other,0);a.HandleNotify(object,2);ck(a.IsActive(3.0)&&freed==old_free);
   if(mode==0||mode==3)a.HandleNotify(object,0);
   else if(mode==1)a.HandleNotify(object,1);
   else a.HandleNotify(&other,1);
   ck(a.IsActive(3.0)==!deactivate);
   ck(a.GetDuration()==12.5&&a.GetStartTime()==2.0&&a.GetSpeed()==0.5&&a.GetLoopCount()==3.0&&a.GetPriority()==2.5f);
   ck(a.GetTotalDuration()==total&&a.GetEndTime()==finish&&a.GetLastTime()==last);
   ck(a.GetStartWeight()==0.125f&&a.GetWeight()==0.625f&&a.GetEndWeight()==0.25f&&a.GetEaseIn()==0.5&&a.GetEaseOut()==0.75);
   ck(a.GetUncontrolled()==(mode==3));
   if(early){
    ck(!a.Binding.Offsets.Begin()&&!a.Binding.Bones.Begin()&&!a.Binding.Offsets.GetCount()&&!a.Binding.Bones.GetCount());
    ck(freed==old_free+(n?2:0)&&release_count==(n?2:0));
    if(n){ck(release_order[0]==b&&release_order[1]==o);early_frees+=2;}++removed;
   }else{
    ck((uintptr_t)a.Binding.Offsets.Begin()==o&&(uintptr_t)a.Binding.Bones.Begin()==b&&a.Binding.Offsets.GetCount()==n&&a.Binding.Bones.GetCount()==n);
    for(unsigned i=0;i<n;++i){ck(a.Binding.Bones[i]==object+i&&object[i].value==id+i);ck(a.Binding.Offsets[i].Position[0]==float(id+i)*0.125f);}
    ck(freed==old_free&&!release_count);
   }
   // A repeated legal HandleNotify never enters Notify after deactivation.
   a.HandleNotify(&other,0);
   if(deactivate)a.HandleNotify(object,0);
   // These public parameter setters cannot resurrect the deactivated affector.
   a.SetStartTime(1.0);a.SetSpeed(1.0);a.SetLoopCount(2.0);
   a.SetPriority(3.5f);a.SetUncontrolled(true);
   ck(a.GetStartTime()==1.0&&a.GetSpeed()==1.0&&a.GetLoopCount()==2.0&&a.GetPriority()==3.5f&&a.GetUncontrolled());
   ck(a.IsActive(3.0)==!deactivate);
   a.Advance(3.0,4.0);ck(affected==old_affect+1+(!deactivate));
   ck(allocated==old_alloc+2+(n?2:0));
   ck(freed==old_free+(early&&n?2:0));
   ck((uintptr_t)keep.Binding.Offsets.Begin()==ko&&(uintptr_t)keep.Binding.Bones.Begin()==kb);
   ck(keep.Binding.Bones[0]==&other&&keep.Binding.Offsets[0].Position[0]==float(other.value)*0.125f);
  }
  ck(live==2&&freed==old_free+(n?2:0)&&release_count==(n?2:0));
  if(n){ck(release_order[0]==b&&release_order[1]==o);if(!early)normal_frees+=2;}
 }
 ck(!live&&allocated==old_alloc+2+(n?2:0)&&freed==old_free+2+(n?2:0));
 ck(release_order[n?2:0]==kb&&release_order[n?3:1]==ko);
 normal_frees+=2;
}
int main(){
 for(unsigned i=0;i<512;++i)one(i,(i*19)%129,i%4);
 ck(removed==(DUKEMP_XBOX_GRANNY_RELEASE_INACTIVE_BINDING?128u:0u));
 ck(allocated==freed&&freed==normal_frees+early_frees&&live==0);
 ck(early_frees==(DUKEMP_XBOX_GRANNY_RELEASE_INACTIVE_BINDING?254u:0u));
 printf("PASS %u checks %u alloc/free %u/%u early %u normal %u affect %u\n",checks,removed,allocated,freed,early_frees,normal_frees,affected);
}
