
// Independent byte-by-byte projection of lawful synthetic source-shaped rows.
static uint32_t made,retired,changed,live_count,peak_count,before_best,after_best;
static cas::bspline_motion* current[4];
static void oracle(const array<real32>&a,unsigned width,uint32_t* out){
 for(unsigned i=0;i<VB_FIELDS;++i)out[i]=0;
 const unsigned count=a.GetCount();const real32*values=a.Begin();
 if(!count){ck(values==0);return;}
 ck(values&&count%width==0);
 const unsigned rows=count/width,raw=count*sizeof(real32);
 const unsigned char *bytes=(const unsigned char*)values;
 unsigned varying=0;
 for(unsigned k=0;k<width;++k)for(unsigned col=0;col<4;++col){
  unsigned char start=bytes[k*4+col];bool all_same=true;
  for(unsigned row=1;row<rows;++row)if(bytes[(row*width+k)*4+col]!=start){all_same=false;break;}
  if(!all_same)++varying;
 }
 bool all_top=true;
 for(unsigned j=0;j<count;++j)if(bytes[j*4]!=0||bytes[j*4+1]!=0){all_top=false;break;}
 const unsigned plane_proposed=((8+5*width+rows*varying+3)/4)*4;
 const unsigned top_proposed=((8+2*count+3)/4)*4;
 const unsigned plane=plane_proposed<raw?plane_proposed:raw;
 const unsigned top=all_top&&top_proposed<raw?top_proposed:raw;
 const unsigned best=plane<top?plane:top;
 out[VB_OWNERS]=1;out[VB_ROWS]=rows;out[VB_REQUESTED]=raw;out[VB_USABLE]=malloc_usable_size((void*)values);
 out[VB_PLANE_BYTES]=plane;out[VB_PLANE_ELIGIBLE]=plane<raw;out[VB_VARIABLE_PLANES]=varying;
 out[VB_TOP16_BYTES]=top;out[VB_TOP16_ELIGIBLE]=top<raw;out[VB_BEST_BYTES]=best;out[VB_BEST_ELIGIBLE]=best<raw;
}
static unsigned owner_best(const cas::bspline_motion& a){
 uint32_t v[VB_FIELDS];unsigned sum=0;
 oracle(a.Positions,3,v);sum+=v[VB_BEST_BYTES];
 oracle(a.Rotations,4,v);sum+=v[VB_BEST_BYTES];
 oracle(a.Scales,9,v);sum+=v[VB_BEST_BYTES];
 return sum;
}
static uint32_t max_raw,max_plane_save,max_top_save,max_best_save,ever_plane,ever_top,ever_best;
static void inspect(){
 volatile granny_value_byteplane_receipt_t&r=duke_granny_value_byteplane_receipt;
 ck(r.size==248&&r.version==1&&r.sequence==2*(made+retired+changed)&&!r.invalid&&!vbp_busy);
 ck(r.status==(made?1u:0u)&&r.owner_thread==(made?28u:0u));
 ck(r.events==made+retired+changed&&r.created==made&&r.retiring==retired&&r.basis==changed);
 ck(r.live==live_count&&r.peak==peak_count&&made-retired==live_count);
 ck(r.basis_before_best==before_best&&r.basis_after_best==after_best);
 uint32_t sums[4][VB_FIELDS]={};unsigned seen=0;
 for(unsigned k=0;k<4;++k)if(current[k]){
  ++seen;const cas::bspline_motion&a=*current[k];
  const array<real32>*p[3]={&a.Positions,&a.Rotations,&a.Scales};const unsigned w[3]={3,4,9};
  for(unsigned c=0;c<3;++c){uint32_t values[VB_FIELDS];oracle(*p[c],w[c],values);
   for(unsigned i=0;i<VB_FIELDS;++i){sums[c+1][i]+=values[i];sums[0][i]+=values[i];}
  }
 }
 ck(seen==live_count);
 for(unsigned c=0;c<4;++c)for(unsigned i=0;i<VB_FIELDS;++i)ck(r.group[c].item[i]==sums[c][i]);
 const uint32_t* t=sums[0];
 if(max_raw<t[VB_REQUESTED])max_raw=t[VB_REQUESTED];
 if(max_plane_save<t[VB_REQUESTED]-t[VB_PLANE_BYTES])max_plane_save=t[VB_REQUESTED]-t[VB_PLANE_BYTES];
 if(max_top_save<t[VB_REQUESTED]-t[VB_TOP16_BYTES])max_top_save=t[VB_REQUESTED]-t[VB_TOP16_BYTES];
 if(max_best_save<t[VB_REQUESTED]-t[VB_BEST_BYTES])max_best_save=t[VB_REQUESTED]-t[VB_BEST_BYTES];
 if(ever_plane<t[VB_PLANE_ELIGIBLE])ever_plane=t[VB_PLANE_ELIGIBLE];
 if(ever_top<t[VB_TOP16_ELIGIBLE])ever_top=t[VB_TOP16_ELIGIBLE];
 if(ever_best<t[VB_BEST_ELIGIBLE])ever_best=t[VB_BEST_ELIGIBLE];
}
static void fill_pair(array<real32>&a,array<real32>&b,unsigned rows,unsigned width,unsigned seed){
 if(!rows)return;
 a.Allocate(rows*width);b.Allocate(rows*width);
 const float q[4][4]={{0.75f,-0.625f,0.0625f,0.03125f},{0.625f,-0.75f,-0.0625f,0.03125f},{-0.75f,0.625f,0.03125f,-0.0625f},{-0.625f,0.75f,-0.03125f,0.0625f}};
 for(unsigned row=0;row<rows;++row)for(unsigned k=0;k<width;++k){
  real32 v=0;
  if(width==4)v=q[(row+seed)%4][k];
  else if(seed%4==0)v=real32((row+k+seed)%31)*0.03125f;
  else if(seed%4==1){uint32_t word=0x3e800000u|(((row*5+k+seed)&0x7fffu)<<1);memcpy(&v,&word,4);}
  else if(seed%4==2){uint32_t word=0x3f000000u|((row+k*7+seed)&0x7fffffu);memcpy(&v,&word,4);}
  else {uint32_t word=0x3f000000u|((row*6401+k*317+seed)&0x7fffffu);memcpy(&v,&word,4);}
  if(width==9&&k%4==0)v+=1.0f;
  a[row*width+k]=b[row*width+k]=v;
 }
}
static void exact(const oracle_base::bspline_motion&a,const cas::bspline_motion&b){
 const array<real32>*av[3]={&a.Positions,&a.Rotations,&a.Scales};
 const array<real32>*bv[3]={&b.Positions,&b.Rotations,&b.Scales};
 for(unsigned c=0;c<3;++c){ck(av[c]->GetCount()==bv[c]->GetCount());for(unsigned i=0;i<av[c]->GetCount();++i)eq((*av[c])[i],(*bv[c])[i]);}
}
static void construct(oracle_base::bspline_motion*&a,unsigned slot,unsigned seed){
 a=new oracle_base::bspline_motion;cas::bspline_motion*b=new cas::bspline_motion;
 const unsigned n[8]={0,1,2,5,16,31,64,129};
 fill_pair(a->Positions,b->Positions,n[seed%8],3,seed);
 fill_pair(a->Rotations,b->Rotations,n[(seed/3+slot)%8],4,seed+1);
 fill_pair(a->Scales,b->Scales,n[(seed/5+slot+3)%8],9,seed+2);
 const unsigned live0=live,alloc0=arr_alloc,free0=arr_free,scalar0=scalar_alloc;
 b->ConstructDone();current[slot]=b;++made;++live_count;if(live_count>peak_count)peak_count=live_count;
 ck(live==live0&&arr_alloc==alloc0&&arr_free==free0&&scalar_alloc==scalar0);
 exact(*a,*b);inspect();
}
static void change(oracle_base::bspline_motion&a,unsigned slot,unsigned k){
 const float matrices[3][9]={{0,-1,0,1,0,0,0,0,1},{-1,0,0,0,1,0,0,0,1},{0.5f,0.25f,0,0,1.25f,0.125f,0,0,0.75f}};
 const float moves[3][3]={{0.125f,-0.75f,2},{-1,0.5f,0.25f},{0.375f,-0.625f,0.875f}};
 cas::bspline_motion&b=*current[slot];
 before_best+=owner_best(b);
 const unsigned live0=live,alloc0=arr_alloc,free0=arr_free,scalar0=scalar_alloc;
 a.ChangeBasis(moves[k],matrices[k]);b.ChangeBasis(moves[k],matrices[k]);++changed;
 ck(live==live0&&arr_alloc==alloc0&&arr_free==free0&&scalar_alloc==scalar0);
 after_best+=owner_best(b);exact(a,b);inspect();
}
static void destroy(oracle_base::bspline_motion*&a,unsigned slot){
 cas::bspline_motion*b=current[slot];const unsigned n=!!b->Positions.GetCount()+!!b->Rotations.GetCount()+!!b->Scales.GetCount();
 const unsigned free0=arr_free,alloc0=arr_alloc,scalar0=scalar_free;
 delete b;current[slot]=0;++retired;--live_count;
 ck(arr_free==free0+n&&arr_alloc==alloc0&&scalar_free==scalar0+1);
 delete a;a=0;inspect();
}
int main(){
 const uint32_t endian=1;ck(*(const unsigned char*)&endian==1);
 inspect();
 for(unsigned s=0;s<64;++s){
  oracle_base::bspline_motion*a[4]={};
  for(unsigned k=0;k<4;++k)construct(a[k],k,s*4+k);
  for(unsigned k=0;k<3;++k)for(unsigned j=0;j<4;++j)change(*a[j],j,k);
  for(unsigned j=0;j<4;++j)destroy(a[(j+s)%4],(j+s)%4);
  ck(!live&&arr_alloc==arr_free&&scalar_alloc==scalar_free);
 }
 ck(made==256&&retired==256&&changed==768&&!live_count&&peak_count==4&&ever_plane&&ever_top&&ever_best);
 printf("PASS %llu checks %u/%u/%u events, peak%u actual arrays %u/%u, raw-max %u plane-save-max %u top16-save-max %u best-save-max %u eligible maxima %u/%u/%u basis before/after %u/%u\n",
   (unsigned long long)checks,made,retired,changed,peak_count,arr_alloc,arr_free,max_raw,max_plane_save,max_top_save,max_best_save,ever_plane,ever_top,ever_best,before_best,after_best);
}
