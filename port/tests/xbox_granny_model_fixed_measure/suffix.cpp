
static uint32_t tot[FM_COHORTS][FM_NUM],peak[FM_COHORTS][FM_NUM],last[FM_COHORTS][FM_NUM],models,owners;
template<class T>static void oracle(uint32_t*v,const array<T>&a,unsigned n){
 ck(a.GetCount()==n&&(a.Begin()!=0)==(n!=0));
 const unsigned requested=n*sizeof(T),usable=n?malloc_usable_size((void*)a.Begin()):0;
 ck(usable>=requested);
 ++v[FM_ARRAYS];v[FM_OWNERS]+=(n?1:0);v[FM_ELEMENTS]+=n;v[FM_REQUESTED]+=requested;
 v[FM_USABLE]+=usable;v[FM_ROUNDING]+=usable-requested;if(n)++owners;
}
static void inspect(){
 volatile granny_model_fixed_receipt_t&r=duke_granny_model_fixed_receipt;
 ck(r.size==548&&r.version==1&&r.sequence==2*models&&r.models==models&&!r.invalid&&!fm_busy);
 ck(r.status==(models?1:0)&&r.owner_thread==(models?28:0));
 for(unsigned c=0;c<FM_COHORTS;++c)for(unsigned j=0;j<FM_NUM;++j)
  ck(r.total[c][j]==tot[c][j]&&r.largest[c][j]==peak[c][j]&&r.last[c][j]==last[c][j]);
 ck(duke_granny_model_owner_receipt.models==models&&!duke_granny_model_owner_receipt.invalid);
}
static void one(unsigned id){
 const unsigned nm=(id*7)%33;collection<mesh> owner;counted<mesh> c[32];
 uint32_t vals[FM_COHORTS][FM_NUM]={};
 {
  skeleton s;s.Bones.SetCount(1+id%9);
  for(unsigned i=0;i<nm;++i){
   c[i].Owner=&owner;c[i].Object.p=new mesh;
   {skeleton_mesh x(c+i);s.Meshes.Append(x);}
   mesh&m=*c[i].Object.p;
   const unsigned b=(id+i*3)%20,p=(id*11+i*3)%129,n=(id*3+i*7)%81,col=(id+i)%57,w=(id*13+i)%193,cp=(id+i*17)%47;
   m.Points.Allocate(p);m.Normals.Allocate(n);m.vertex_colors.Allocate(col);
   m.Weights.Allocate(w);m.Copies.Allocate(cp);
   for(unsigned j=0;j<b;++j)m.Bones.Append(mesh_bone());
   for(unsigned j=0;j<b;++j){unsigned k=(id*3+i*5+j)%43;m.Bones[j].Weights.Allocate(k);oracle(vals[5],m.Bones[j].Weights,k);}
   oracle(vals[1],m.Points,p);oracle(vals[2],m.Normals,n);oracle(vals[3],m.vertex_colors,col);
   oracle(vals[4],m.Weights,w);oracle(vals[6],m.Copies,cp);
   ck(c[i].ReferenceCount==1&&!c[i].LockCount);
  }
  for(unsigned k=1;k<FM_COHORTS;++k)for(unsigned j=0;j<FM_NUM;++j)vals[0][j]+=vals[k][j];
  const unsigned l0=live;
  note_model_owner(s,&owner,28);note_model_fixed(s,&owner,28);
  ck(live==l0);
  for(unsigned k=0;k<FM_COHORTS;++k)for(unsigned j=0;j<FM_NUM;++j){
   tot[k][j]+=vals[k][j];last[k][j]=vals[k][j];if(peak[k][j]<vals[k][j])peak[k][j]=vals[k][j];
  }
  ++models;inspect();
  for(unsigned i=0;i<nm;++i){ck(c[i].ReferenceCount==1&&!c[i].LockCount&&c[i].Object.IsOwned());}
 }
 for(unsigned i=0;i<nm;++i){ck(!c[i].ReferenceCount&&!c[i].LockCount);delete c[i].Object.p;c[i].Object.p=0;}
 ck(!live);
}
int main(){
 inspect();
 for(unsigned i=0;i<128;++i)one(i);
 ck(owners==tot[0][FM_OWNERS]&&tot[0][FM_REQUESTED]+tot[0][FM_ROUNDING]==tot[0][FM_USABLE]);
 printf("PASS %u checks %u models %u typed actual owners\\n",checks,models,owners);
 for(unsigned k=0;k<FM_COHORTS;++k)printf("cohort%u %u %u %u %u %u %u\\n",k,tot[k][0],tot[k][1],tot[k][2],tot[k][3],tot[k][4],tot[k][5]);
}
