
static void init_mesh(mesh &m,unsigned n,bool packed,unsigned seed){
 m.Points.Allocate(n,false);m.Bones.SetCount(2);
 m.Bones[0].Name.name="A";m.Bones[1].Name.name="B";
 if(packed){m.WeightedCount=n;m.Weights.Allocate(n*5,false);m.Copies.Allocate(n,false);
  for(unsigned i=0;i<n;++i){m.Weights[i*5].Number=2;m.Weights[i*5+1].Number=0;m.Weights[i*5+2].Weight=((i+seed)&1)?0.75f:0.25f;
   m.Weights[i*5+3].Number=1;m.Weights[i*5+4].Weight=((i+seed)&1)?0.25f:0.75f;m.Copies[i]=0;}
 }else{
  for(unsigned b=0;b<2;++b){array<weight_word>&w=m.Bones[b].Weights;w.Allocate(n+2,false);w[0].Number=0;w[1].Number=n;
   for(unsigned i=0;i<n;++i)w[i+2].Weight=((i+seed)&1)==(b==0)?0.75f:0.25f;}
 }
}
static void clone(skeleton &out,const skeleton &original,bool skip){
 ResultRef Result={&out};const growing_array<skeleton_mesh>&Meshes=original.Meshes;
 if(skip){
    growing_array<skeleton_mesh> &destination = Result.GetPointer()->Meshes;
    destination.Reserve(Meshes.GetCount());
    for (uint32 Each = 0; Each < Meshes.GetCount(); ++Each) {
        const skeleton_mesh &source = Meshes[Each];
        skeleton_mesh temporary(source.Mesh);
        temporary.Binding.Skeleton = source.Binding.Skeleton;
        skeleton_mesh &copy = destination.Append(temporary);
        copy.field_0 = source.field_0;
        copy.Textures = source.Textures;
        copy.Binding.field_4 = source.Binding.field_4;
    }
 }else Result.GetPointer()->Meshes=Meshes;
}
static uint64_t inspect(const skeleton &a,const skeleton &b,bool skip){
 ck(a.Meshes.GetCount()==b.Meshes.GetCount());uint64_t bytes=0;
 for(unsigned i=0;i<a.Meshes.GetCount();++i){
  const skeleton_mesh &x=a.Meshes[i],&y=b.Meshes[i];
  ck(x.Mesh.ptr==y.Mesh.ptr&&x.Mesh.count.p==y.Mesh.count.p&&x.field_0.p==y.field_0.p&&x.Textures.GetCount()==y.Textures.GetCount());
  ck(x.Binding.Skeleton==y.Binding.Skeleton);
  for(unsigned t=0;t<x.Textures.GetCount();++t)ck(x.Textures[t].p==y.Textures[t].p);
  ck(x.Binding.field_4.GetCount()==y.Binding.field_4.GetCount());
  for(unsigned k=0;k<x.Binding.field_4.GetCount();++k)ck(x.Binding.field_4[k]==y.Binding.field_4[k]);
  if(skip)ck(!y.Binding.BoneIndices.GetCount()&&!y.Binding.BoneOfPoint.GetCount());
  else{
   ck(x.Binding.BoneIndices.GetCount()==y.Binding.BoneIndices.GetCount()&&x.Binding.BoneOfPoint.GetCount()==y.Binding.BoneOfPoint.GetCount());
   ck(x.Binding.BoneIndices.Begin()!=y.Binding.BoneIndices.Begin()&&x.Binding.BoneOfPoint.Begin()!=y.Binding.BoneOfPoint.Begin());
   for(unsigned k=0;k<x.Binding.BoneIndices.GetCount();++k)ck(x.Binding.BoneIndices[k]==y.Binding.BoneIndices[k]);
   for(unsigned k=0;k<x.Binding.BoneOfPoint.GetCount();++k)ck(x.Binding.BoneOfPoint[k]==y.Binding.BoneOfPoint[k]);
   bytes+=4ull*(x.Binding.BoneIndices.GetCount()+x.Binding.BoneOfPoint.GetCount());
  }
 }
 return bytes;
}
static void final_compare(const skeleton &a,const skeleton &b,unsigned seed){
 ck(a.Meshes.GetCount()==b.Meshes.GetCount());
 for(unsigned i=0;i<a.Meshes.GetCount();++i){
  const skeleton_mesh &x=a.Meshes[i],&y=b.Meshes[i];
  ck(x.Binding.Skeleton==&a&&y.Binding.Skeleton==&b);
  ck(x.Mesh.ptr==y.Mesh.ptr&&x.Mesh.count.p==y.Mesh.count.p&&x.field_0.p==y.field_0.p&&x.Textures.GetCount()==y.Textures.GetCount());
  for(unsigned t=0;t<x.Textures.GetCount();++t)ck(x.Textures[t].p==y.Textures[t].p);
  ck(x.Binding.field_4.GetCount()==y.Binding.field_4.GetCount());
  for(unsigned k=0;k<x.Binding.field_4.GetCount();++k)ck(x.Binding.field_4[k]==y.Binding.field_4[k]);
  ck(x.Binding.BoneIndices.GetCount()==2&&y.Binding.BoneIndices.GetCount()==2&&x.Binding.BoneIndices[0]==2&&y.Binding.BoneIndices[0]==2&&x.Binding.BoneIndices[1]==1&&y.Binding.BoneIndices[1]==1);
  ck(x.Binding.BoneOfPoint.GetCount()==y.Binding.BoneOfPoint.GetCount());
  for(unsigned p=0;p<x.Binding.BoneOfPoint.GetCount();++p){unsigned want=((p+i+seed)&1)?2:1;ck(x.Binding.BoneOfPoint[p]==want&&y.Binding.BoneOfPoint[p]==want);}
 }
}
static void one(unsigned n,unsigned seed){
 mesh m[8];Owner mesh_owner[8]={},name_owner[8]={},texture_owner[4]={};
 uint64_t duplicate=0;unsigned expected_texture[4]={};
 {
  skeleton source;source.Meshes.Reserve(n);
  for(unsigned i=0;i<n;++i){
   unsigned points=1+(seed*7+i*13)%79;init_mesh(m[i],points,(seed+i)&1,seed+i);
   MeshRef r(&m[i],&mesh_owner[i]);skeleton_mesh t(r);t.Binding.Skeleton=&source;
   skeleton_mesh &s=source.Meshes.Append(t);
   s.field_0=Ref(&name_owner[i]);for(unsigned j=0;j<(seed+i)%4;++j){s.Textures.Append(Ref(&texture_owner[j]));++expected_texture[j];}
   s.Binding.field_4.Allocate((seed+i)%5,false);for(unsigned j=0;j<s.Binding.field_4.GetCount();++j)s.Binding.field_4[j]=seed+i+j;
   duplicate+=4ull*(points+2);
  }
  source.Relink();
  {
   skeleton base,fast;
   copied=0;track=true;clone(base,source,false);track=false;uint64_t normal=copied;
   copied=0;track=true;clone(fast,source,true);track=false;uint64_t candidate=copied;
   ck(inspect(source,base,false)==duplicate);ck(inspect(source,fast,true)==0);
   ck(normal==candidate+duplicate);baseline_bytes+=normal;skipped_bytes+=duplicate;
   for(unsigned i=0;i<n;++i)ck(mesh_owner[i].refs==3&&name_owner[i].refs==3);
   for(unsigned j=0;j<4;++j)ck(texture_owner[j].refs==3*expected_texture[j]);
   base.Relink();fast.Relink();final_compare(source,base,seed);final_compare(source,fast,seed);final_compare(base,fast,seed);
  }
  for(unsigned i=0;i<n;++i)ck(mesh_owner[i].refs==1&&name_owner[i].refs==1);
  for(unsigned j=0;j<4;++j)ck(texture_owner[j].refs==expected_texture[j]);
 }
 for(unsigned i=0;i<8;++i)ck(!mesh_owner[i].refs&&!name_owner[i].refs);
 for(unsigned i=0;i<4;++i)ck(!texture_owner[i].refs);
 ++cases;
}
int main(){
 for(unsigned n=0;n<=8;++n)for(unsigned s=0;s<32;++s)one(n,s);
 ck(cases==288&&skipped_bytes<=baseline_bytes);
 printf("PASS %u checks %u cases baseline_copied=%llu skipped=%llu\n",checks,cases,(unsigned long long)baseline_bytes,(unsigned long long)skipped_bytes);
 return 0;
}
