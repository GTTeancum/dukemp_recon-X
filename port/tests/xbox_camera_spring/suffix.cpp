int main(){
 game_module_t g;unsigned checks=0,cases=0;
 const float dtv[]={1.f/60,1.f/30,.2f,.3f,.4f,.45f,.5f};
 const float kv[]={2.5f,5.f},mv[]={.001f,1.f};
 for(float dt:dtv)for(float k:kv)for(float m:mv)for(unsigned axis=0;axis<3;axis++)for(int sign:{-1,1}){
  vec3_t pos,target;pos.x[axis]=(float)(sign*100);long double oracle=pos.x[axis];++cases;
  for(unsigned step=0;step<8;++step){
   const long double d=std::fabs(oracle);
   if(d>=m)oracle=(oracle<0?-1.L:1.L)*(d+((long double)m-d)*k*dt);
   g.apply_camera_spring(&pos,pos,target,target,k,.1f,m,dt);
   long double e=std::fabs((long double)pos.x[axis]-oracle),tol=std::fmax(.001L,std::fabs(oracle)*.00003L);
   if(!std::isfinite(pos.x[axis])||e>tol||pos.x[(axis+1)%3]!=0||pos.x[(axis+2)%3]!=0)return 1;
   ++checks;
  }
  if(k==5&&m==.001f&&dt==dtv[0]&&std::fabs(pos.x[axis])>60)return 2;
  if(k==5&&m==.001f&&dt==.5f&&std::fabs(pos.x[axis])<2000)return 3;
 }
 std::printf("PASS %u cases %u exact-source scalar steps; normal converges, slow alternates/expands\n",cases,checks);
 return cases==168&&checks==1344?0:4;
}
