static uint32_t bits(float f){uint32_t u;memcpy(&u,&f,4);return u;}
static void eq(float a,float b){ck(bits(a)==bits(b));}
static void transform_eq(transform const&a,transform const&b){
 for(unsigned i=0;i<3;++i){eq(a.Position[i],b.Position[i]);++components;}
 for(unsigned i=0;i<4;++i){eq(a.Rotation[i],b.Rotation[i]);++components;}
 for(unsigned y=0;y<3;++y)for(unsigned i=0;i<3;++i){eq(a.Scale[y][i],b.Scale[y][i]);++components;}
}
struct key {unsigned n,tag;};
static bool same(key a,key b){return a.n==b.n&&a.tag==b.tag;}
struct pair_t {original::bspline_motion*a;cas::bspline_motion*b;key keys[3];};
static void make_values(array<float>&a,array<float>&b,unsigned n,unsigned width,unsigned seed){
 if(!n)return;a.Allocate(n*width);b.Allocate(n*width);
 const float q[4][4]={{0.75f,-0.625f,0.0625f,0.03125f},{0.625f,-0.75f,-0.0625f,0.03125f},{-0.75f,0.625f,0.03125f,-0.0625f},{-0.625f,0.75f,-0.03125f,0.0625f}};
 for(unsigned j=0;j<n;++j)for(unsigned d=0;d<width;++d){
  float v=float(int((seed+j*7+d*3)%31)-15)*0.03125f;
  if(width==4)v=q[j%4][d];
  if(width==9&&d%4==0)v+=1.0f;
  a[j*width+d]=b[j*width+d]=v;
 }
}
static void init(pair_t&x,unsigned seed,unsigned i){
 x.a=new original::bspline_motion;x.b=new cas::bspline_motion;
 for(unsigned k=0;k<3;++k){
  const unsigned k0=seed%2&&k==1?0:k;
  const unsigned n=(seed+k0)%7?1+(seed+k0*3)%11:0;
  const unsigned tag=(i==3?15:0)+k0;
  x.keys[k].n=n;x.keys[k].tag=tag;
  if(!n)continue;
  x.a->Knots[k].Allocate(n+3);float*p=x.b->Knots[k].Allocate(n+3);
  float value=float(tag)*0.125f;
  for(unsigned j=0;j<n;++j){value+=0.25f+float((seed+j)%3)*0.125f;x.a->Knots[k][j+3]=p[j+3]=value;}
  for(int j=2;j>=0;--j)x.a->Knots[k][j]=p[j]=p[j+1]-1.0f;
 }
 x.a->PositionKnots=x.b->PositionKnots=(seed+i)%3;
 x.a->RotationKnots=x.b->RotationKnots=(seed/3+i)%3;
 x.a->ScaleKnots=x.b->ScaleKnots=(seed/9+i)%3;
 x.a->PositionDegree=x.b->PositionDegree=seed&3;
 x.a->RotationDegree=x.b->RotationDegree=(seed>>2)&3;
 x.a->ScaleDegree=x.b->ScaleDegree=(seed>>4)&3;
 make_values(x.a->Positions,x.b->Positions,x.keys[x.a->PositionKnots].n,3,seed+i);
 make_values(x.a->Rotations,x.b->Rotations,x.keys[x.a->RotationKnots].n,4,seed+i);
 make_values(x.a->Scales,x.b->Scales,x.keys[x.a->ScaleKnots].n,9,seed+i);
}
static void physical(const pair_t&x){
 for(unsigned k=0;k<3;++k){
  ck(x.a->Knots[k].GetCount()==x.b->Knots[k].GetCount());
  for(unsigned j=0;j<x.a->Knots[k].GetCount();++j)eq(x.a->Knots[k][j],x.b->Knots[k][j]);
 }
}
static void exercise(pair_t&x){
 const float matrices[3][9]={{0,-1,0,1,0,0,0,0,1},{-1,0,0,0,1,0,0,0,1},{0.5f,0.25f,0,0,1.25f,0.125f,0,0,0.75f}};
 const float moves[3][3]={{0.125f,-0.75f,2},{-1,0.5f,0.25f},{0.375f,-0.625f,0.875f}};
 for(unsigned pass=0;pass<4;++pass){
  physical(x);eq(x.a->GetDuration(),x.b->GetDuration());
  double t[80];unsigned nt=0;t[nt++]=-3.0;t[nt++]=0.0;
  for(unsigned k=0;k<3;++k)if(x.keys[k].n){
   const unsigned n=x.keys[k].n;const array<float>&a=x.a->Knots[k];
   t[nt++]=a[3]-0.125;t[nt++]=a[n+2]+0.125;
   for(unsigned j=0;j<n;++j){t[nt++]=a[j+3];if(j)t[nt++]=(double(a[j+2])+double(a[j+3]))*.5;}
  }
  ck(nt<=80);
  for(unsigned j=0;j<nt;++j){transform a,b;ck(x.a->Sample(t[j],j&1,a)==x.b->Sample(t[j],j&1,b));transform_eq(a,b);++samples;}
  if(pass<3){x.a->ChangeBasis(moves[pass],matrices[pass]);x.b->ChangeBasis(moves[pass],matrices[pass]);++bases;}
 }
}
static uint32_t sc_success,sc_failed,rows,unique,duplicates,shared_groups,shared_rows,skipped,req,use,metareq;
static void inspect(){
 volatile cas::granny_knot_share_receipt_t&r=cas::duke_granny_knot_share_receipt;
 ck(r.version==1&&r.size==100&&r.started==sc_success+sc_failed&&r.successful==sc_success&&r.failed==sc_failed&&r.sequence==4*(sc_success+sc_failed)&&!r.active&&!r.invalid);
 ck(r.rows==rows&&r.unique==unique&&r.duplicates==duplicates&&r.groups_shared==shared_groups&&r.rows_shared==shared_rows&&r.groups_skipped==skipped&&r.duplicate_requested==req&&r.duplicate_usable==use&&r.metadata_requested==metareq&&r.metadata_usable>=metareq);
 ck(!cas::kss_active&&!cas::kss_busy&&!cas::kss_token&&!cas::kss_group_count&&!cas::kss_dup_count);
 for(unsigned j=0;j<cas::KSS_GROUP_CAP;++j)ck(!cas::kss_groups[j].row&&!cas::kss_groups[j].count&&!cas::kss_groups[j].hash&&!cas::kss_groups[j].first&&!cas::kss_groups[j].last&&!cas::kss_groups[j].duplicates);
 for(unsigned j=0;j<cas::KSS_DUP_CAP;++j)ck(!cas::kss_duplicates[j].row&&!cas::kss_duplicates[j].next);
}
static void construct(pair_t p[4],unsigned seed,bool success,bool allow){
 const unsigned alloc0=arr_alloc,free0=arr_free,scalar0=scalar_alloc;
 const uint32_t token=cas::duke_granny_knot_share_begin(28);ck(token!=0);
 aux_allow=allow?1:0;
 unsigned local_rows=0,local_unique=0,local_dups=0,local_groups=0,local_req=0,local_use=0;
 bool repeat[12]={};const float *before[12]={};
 for(unsigned i=0;i<4;++i){init(p[i],seed,i);cas::kss_note(p[i].b->Knots,28);}
 for(unsigned i=0;i<12;++i){
  pair_t&x=p[i/3];unsigned k=i%3;if(!x.keys[k].n)continue;
  before[i]=x.b->Knots[k].Begin();ck(before[i]&&x.b->Knots[k].Owned());++local_rows;
  for(unsigned j=0;j<i;++j)if(before[j]&&same(x.keys[k],p[j/3].keys[j%3])){repeat[i]=true;break;}
  if(repeat[i]){++local_dups;local_req+=(x.keys[k].n+3)*4;local_use+=malloc_usable_size(const_cast<float*>(before[i]));}
  else ++local_unique;
 }
 for(unsigned i=0;i<12;++i)if(before[i]&&!repeat[i]){
  for(unsigned j=i+1;j<12;++j)if(before[j]&&same(p[i/3].keys[i%3],p[j/3].keys[j%3])){++local_groups;break;}
 }
 const unsigned pre_arr=arr_alloc,pre_frees=arr_free,pre_scalar=scalar_alloc;
 ck(pre_arr>alloc0&&pre_frees==free0&&pre_scalar==scalar0+8);
 cas::duke_granny_knot_share_end(token,success?1u:0u,28);
 if(success){++sc_success;rows+=local_rows;unique+=local_unique;duplicates+=local_dups;
  if(allow){shared_groups+=local_groups;shared_rows+=local_dups;req+=local_req;use+=local_use;metareq+=local_groups*sizeof(cas::knot_shared_owner);}
  else skipped+=local_groups;
 }else ++sc_failed;
 ck(arr_alloc==pre_arr&&arr_free==pre_frees+(success&&allow?local_dups:0)&&scalar_alloc==pre_scalar+(success&&allow?local_groups:0));
 for(unsigned i=0;i<12;++i)if(before[i]){
  const float *after=p[i/3].b->Knots[i%3].Begin();
  bool group=false;for(unsigned j=0;j<12;++j)if(i!=j&&before[j]&&same(p[i/3].keys[i%3],p[j/3].keys[j%3])){group=true;break;}
  ck(p[i/3].b->Knots[i%3].Shared()==(success&&allow&&group));
  if(!success||!allow||!repeat[i])ck(after==before[i]);
  if(success&&allow)for(unsigned j=0;j<i;++j)if(before[j]&&same(p[i/3].keys[i%3],p[j/3].keys[j%3]))ck(after==p[j/3].b->Knots[j%3].Begin());
 }
 inspect();
}
static void destroy_pair(pair_t&x){delete x.a;delete x.b;x.a=0;x.b=0;}
int main(){
 inspect();
 for(unsigned s=0;s<64;++s){
  pair_t a[4],b[4];
  construct(a,s,true,true);construct(b,s,true,(s%3)!=0);
  for(unsigned k=0;k<3;++k)if(a[0].keys[k].n)ck(a[0].b->Knots[k].Begin()!=b[0].b->Knots[k].Begin());
  exercise(a[0]);destroy_pair(a[0]);
  for(unsigned i=1;i<4;++i){exercise(a[i]);destroy_pair(a[i]);}
  for(unsigned i=4;i>0;--i){exercise(b[i-1]);destroy_pair(b[i-1]);}
  ck(!live&&arr_alloc==arr_free&&scalar_alloc==scalar_free);
 }
 for(unsigned s=0;s<8;++s){pair_t a[4];construct(a,s,false,true);for(unsigned i=0;i<4;++i){exercise(a[i]);destroy_pair(a[i]);}ck(!live);}
 ck(shared_rows>0&&skipped>0&&sc_failed==8&&sc_success==128&&components==16*samples);
 printf("PASS %llu checks %llu samples %llu components %llu basis scopes %u/%u rows %u groups %u duplicates %u shared %u/%u skipped %u request %u usable %u metadata %u\n",(unsigned long long)checks,(unsigned long long)samples,(unsigned long long)components,(unsigned long long)bases,sc_success,sc_failed,rows,unique,duplicates,shared_groups,shared_rows,skipped,req,use,metareq);
}
