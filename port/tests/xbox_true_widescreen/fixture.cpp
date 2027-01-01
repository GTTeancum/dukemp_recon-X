#if defined(DUKEMP_XBOX_TRUE_WIDESCREEN) && DUKEMP_XBOX_TRUE_WIDESCREEN
static constexpr bool enabled=true;
static bool draw(rect_t&a,rect_t&b,const c_item_t*c){return wide_bitmap(a,b,c);}
#else
static constexpr bool enabled=false;
static bool draw(rect_t&a,rect_t&b,const c_item_t*){return wide_bitmap(a,b);}
#endif
int main(){
 c_item_t black={0x40,"ui/shd_global/black_background.shd"};
 c_item_t anonymous={0xc0,"ui/shd_global/black_background.shd"};
 c_item_t art={0x40,"ui/shd_global/other.shd"};
 c_item_t suffix={0x40,"ui/shd_global/black_background.shd.extra"};
 const int sizes[][2]={{640,480},{800,600},{1280,720}};
 for(auto &m:sizes){
  view_width=m[0];view_height=m[1];const bool hd=m[0]==1280;
  const float x=hd?4.f/3.f:1.f;
  float wx,wy;port_edges(&wx,&wy);ck(near(wx,x)&&near(wy,1));
  port_widescreen=0;port_widescreen_try=-1;
  ck(near(port_camera_angle(90),hd&&enabled?106.2602f:90));
  rect_t r(-1,1,1,-1);project(&r,-5,9);
  ck(near(gl.a,-(enabled?x:1))&&near(gl.b,enabled?x:1)&&near(gl.c,-1)&&near(gl.d,1)&&gl.n==-5&&gl.f==9);
  ui_view_e v={true,rect_t(-3,5,6,-1)};ui_set_pml_ref(&v);
  ck(near(pml_w,enabled?m[0]/x:m[0])&&near(pml_h,m[1]));
  v.dynamic_csystem=false;ui_set_pml_ref(&v);ck(near(pml_w,8)&&near(pml_h,7));
  workspace=rect_t(0,m[0],m[1],0);view=viewport_stack;depth=1;*view=r;has_changed=true;
  rect_t out;ck(rend_get_viewport(&out)&&near(out.l,0)&&near(out.r,m[0])&&near(out.t,m[1])&&near(out.b,0));ck(!rend_get_viewport(&out));
  rect_t nested(-.5f,.5f,.5f,-.5f);rend_viewport(&nested);ck(rend_get_viewport(&out));
  ck(near(out.r-out.l,m[0]*.5f/(enabled?x:1))&&near(out.t-out.b,m[1]*.5f)&&near(out.l+out.r,m[0]));
  ck(view->l==nested.l&&view->r==nested.r);rend_get_workspace(&out);
  ck(near(out.r-out.l,m[0]/(enabled?x:1))&&near(out.t-out.b,m[1]));
  rend_viewport_pop();ck(rend_get_viewport(&out)&&near(out.r,m[0])&&depth==1);rend_get_workspace(&out);ck(near(out.r,m[0]));
  for(const c_item_t* owner:{&black,&anonymous,&art,&suffix,(c_item_t*)nullptr}){
   rect_t pos(-1,1,1,.75f),uv(0,1,1,0);ck(draw(pos,uv,owner));const bool fill=owner==&black;
   const float expect=enabled&&hd&&!fill?1:x;
   ck(near(pos.l,-expect)&&near(pos.r,expect)&&near(pos.b,.75)&&near(pos.t,1));
   ck(near(uv.r-uv.l,enabled&&fill?x:1));
   pos=rect_t(-1,1,1,.75f);uv=rect_t(0,2,1,0);ck(draw(pos,uv,owner));
   ck(near(pos.l,-x)&&near(pos.r,x)&&near(uv.r-uv.l,2*x));
   pos=rect_t(-.8f,.9f,.6f,-.2f);uv=rect_t(0,1,1,0);ck(draw(pos,uv,owner));
   ck(near(pos.l,-.8f)&&near(pos.r,.9f)&&near(uv.r-uv.l,1));
  }
 }
 std::printf("PASS %u exact-source numeric geometry checks, wide=%u\n",checks,unsigned(enabled));
}
