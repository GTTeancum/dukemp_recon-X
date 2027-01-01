static void depth_quad(vertex *p,float z){
 const vertex v[]={{-24,-24,z,0,0},{24,-24,z,1,0},{24,24,z,1,1},{-24,-24,z,0,0},{24,24,z,1,1},{-24,24,z,0,1}};
 memcpy(p,v,sizeof(v));
}
static bool depth_probe(unsigned w,unsigned h,bool d16,const GLuint tex[2],vertex *original,volatile row_t &r){
 GLint db=-1,sb=-1;glGetIntegerv(GL_DEPTH_BITS,&db);glGetIntegerv(GL_STENCIL_BITS,&sb);
 r.depth_bits=db;r.stencil_bits=sb;
 if(!ck(glGetError()==GL_NO_ERROR&&db==(d16?16:24)&&sb==(d16?0:8)&&!glIsEnabled(GL_STENCIL_TEST)))return false;
 if(d16){
  glEnable(GL_STENCIL_TEST);if(!ck(glGetError()==GL_INVALID_OPERATION&&!glIsEnabled(GL_STENCIL_TEST)))return false;++r.stencil_checks;
  glClear(GL_STENCIL_BUFFER_BIT);if(!ck(glGetError()==GL_INVALID_OPERATION))return false;++r.stencil_checks;
  glClearStencil(1);if(!ck(glGetError()==GL_INVALID_OPERATION))return false;++r.stencil_checks;
  glStencilFunc(GL_ALWAYS,1,255);if(!ck(glGetError()==GL_INVALID_OPERATION))return false;++r.stencil_checks;
  glStencilMask(255);if(!ck(glGetError()==GL_INVALID_OPERATION))return false;++r.stencil_checks;
  glStencilOp(GL_KEEP,GL_KEEP,GL_KEEP);if(!ck(glGetError()==GL_INVALID_OPERATION))return false;++r.stencil_checks;
 }
 glDisable(GL_STENCIL_TEST);if(!ck(glGetError()==GL_NO_ERROR))return false;
 vertex *v=(vertex*)pbgl_alloc(sizeof(vertex)*12);if(!ck(v!=nullptr))return false;
 glVertexPointer(3,GL_FLOAT,sizeof(vertex),&v->x);glTexCoordPointer(2,GL_FLOAT,sizeof(vertex),&v->u);
 auto pair=[&](float za,float zb,float clear,GLenum func,bool write,GLuint want)->bool{
  depth_quad(v,za);depth_quad(v+6,zb); // prior actual glFinish, not in-use memory
  glDepthMask(GL_TRUE);glFinish();glClearDepth(clear);glClearColor(0,0,1,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
  glDepthFunc(func);glDepthMask(write?GL_TRUE:GL_FALSE);
  glBindTexture(GL_TEXTURE_2D,tex[0]);glDrawArrays(GL_TRIANGLES,0,6);glBindTexture(GL_TEXTURE_2D,tex[1]);glDrawArrays(GL_TRIANGLES,6,6);glFinish();
  return ck(glGetError()==GL_NO_ERROR&&pixel(w/2,h/2,want)&&pixel(w/2+48,h/2,expected[2]));
 };
 bool ok=true;const GLuint R=expected[0],G=expected[1],B=expected[2];
 glDepthRange(0,1);
 // Widely separated near/far at both ends; same results on D24/D16.
 const float p[][2]={{.751f,.750f},{-.749f,-.750f},{.25f,-.25f},{-.25f,.25f},{.25f,.25f}};
 for(unsigned i=0;i<5&&ok;++i){ok=pair(p[i][0],p[i][1],1.f,GL_LESS,true,i==3?G:R);if(ok)++r.depth_checks;}
 if(ok){ok=pair(.25f,.25f,1.f,GL_LEQUAL,true,G);if(ok)++r.depth_checks;}
 if(ok){ok=pair(.1f,-.1f,.5f,GL_LESS,true,R);if(ok)++r.depth_checks;}
 if(ok){ok=pair(-.1f,-.2f,.5f,GL_LESS,true,B);if(ok)++r.depth_checks;}
 if(ok){ok=pair(.5f,-.5f,1.f,GL_LESS,false,G);if(ok)++r.depth_checks;}
 glDepthRange(.25,.75);
 if(ok){ok=pair(.5f,-.5f,1.f,GL_LESS,true,R);if(ok)++r.depth_checks;}
 glDepthRange(0,1);
 // Distinct near/far source depth values well inside the same D16 quantization bin (both below midpoint; D24 distinct).
 // Require the actual mode's result, not identical 16/24 precision. No tolerance weakening on failure.
 const unsigned bins[]={4096,32768,61440};
 for(unsigned n:bins)if(ok){const float za=(float)(1.0-2.0*((n+.125)/65535.0));const float zb=(float)(1.0-2.0*((n+.375)/65535.0));
  ok=pair(za,zb,1.f,GL_LEQUAL,true,d16?G:R);if(ok)++r.quant_checks;
 }
 glDepthFunc(GL_LEQUAL);glDepthMask(GL_TRUE);glClearDepth(1.f);glFinish();
 glVertexPointer(3,GL_FLOAT,sizeof(vertex),&original->x);glTexCoordPointer(2,GL_FLOAT,sizeof(vertex),&original->u);pbgl_free(v);
 return ok&&ck(glGetError()==GL_NO_ERROR);
}
