namespace cas {
struct rst_affector:animation_affector{
 void*Object;bone_binding Binding;real64 Duration;
 rst_affector(void*p,bool unc):Object(p),Duration(12.5){SetUncontrolled(unc);}
 real64 GetDuration();
 void Notify(void*,int);
 void Affect(real64,real64,real64,real32){
  ++affected;ck(Binding.Offsets.GetCount()==Binding.Bones.GetCount());
  for(uint32 i=0;i<Binding.Bones.GetCount();++i){
   ck(Binding.Bones[i]!=0&&Binding.Offsets[i].Position[0]==float(Binding.Bones[i]->value)*0.125f);
  }
 }
};
