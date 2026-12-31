#!/usr/bin/env python3
"""Extract corrected ordinary controller mapping into a detached synthetic test."""
import hashlib,pathlib,sys
if len(sys.argv)!=4:raise SystemExit('usage: prepare_xbox_sdl_y_smoke.py PORT_ROOT CORRECTED_SDL_C NEW_CPP')
port=pathlib.Path(sys.argv[1]);d=pathlib.Path(sys.argv[2]).read_bytes();out=pathlib.Path(sys.argv[3]);p=(port/'platform/xbox_gamepad.cpp').read_text();i=(port/'platform/input.cpp').read_text();c=(port/'engine/controls.cpp').read_text()
assert hashlib.sha256(d).hexdigest()=='097ac6882921f899bedeb6c1259a6a8af263a49892471f993926c87ea12111b8'
blocks=[]
for field,idx in ((b'sThumbLY',b'1'),(b'sThumbRY',b'4')):
 b=b'        axis = (Sint16)~xpad.'+field+b';\n        if (axis != joystick->axes['+idx+b'].value)\n            SDL_PrivateJoystickAxis(joystick, '+idx+b', axis);'
 assert d.count(b)==1;blocks.append(b.decode())
def take(s,a,b):
 k=s.index(a);return s[k:s.index(b,k+len(a))]
f='''#include <stdint.h>
#include <stdio.h>
#include <math.h>
using Sint16=int16_t;
struct Joy {struct {Sint16 value;} axes[6]; unsigned calls;};
static void SDL_PrivateJoystickAxis(Joy *j,int i,Sint16 v){ if(i!=1&&i!=4)return; j->axes[i].value=v; ++j->calls; }
static void corrected(Joy *joystick,Sint16 ly,Sint16 ry){struct { Sint16 sThumbLY,sThumbRY; } xpad={ly,ry}; Sint16 axis;
'''+ '\n'.join(blocks)+'''
}
'''
f+=take(p,'float axis(Sint16 v)','\n}\nbool port_xbox_pads_started')+'\n'
f+=take(i,'static float axis(float v)','\nvoid gamepad_device_t::process_input()')+'\n'
f+='''struct Trigger {bool down;};
static Trigger trigger_state;
static Trigger *inp_trigger(int){return &trigger_state;}
'''+take(c,'static bool beyond(float v','\n\nstatic float zone')+'\n'
f+=take(i,'static const int directions[3][3]',';  // down + 1, right + 1')+';\n'
f+='''enum {TR_CROSS=0};
static bool crosses[4];
static void hold(int code,bool down){crosses[code]=down;}
static void directions_for(int angle){int pov=angle==10?-1:angle;
'''+take(c,'\t\thold(TR_CROSS,','\n\t\tway.left')+r'''
}
static unsigned long checks;
#define CHECK(x) do{++checks;if(!(x)){printf("HOLD %lu\n",checks);return 1;}}while(0)
int main(){
 const int press[3][2]={{5637,5636},{17695,17695},{29753,29754}};
 const int release[3]={5184,15434,25684};
 const float zone[3]={10*.01f,50*.01f,90*.01f};
 for(int v=-32768;v<=32767;++v){
   Joy j={{{11},{(Sint16)v},{22},{33},{(Sint16)~v},{44}},0};
   corrected(&j,(Sint16)v,(Sint16)~v);
   CHECK(j.calls==2&&j.axes[1].value==(Sint16)~v&&j.axes[4].value==(Sint16)v&&j.axes[0].value==11&&j.axes[2].value==22&&j.axes[3].value==33&&j.axes[5].value==44);
   corrected(&j,(Sint16)v,(Sint16)~v);CHECK(j.calls==2&&j.axes[1].value==(Sint16)~v&&j.axes[4].value==(Sint16)v);
   const float a=axis((Sint16)v);
   CHECK(a==(float)((double)v/(v<0?32768.0:32767.0)));
   const int sign=v<0?-1:1, mag=v<0?-v:v;
   const float q=sign*axis(a)/65535.f;
   for(int k=0;k<3;++k){
     trigger_state.down=false;CHECK(beyond(q,zone[k],0)==(mag>=press[k][v<0]));
     trigger_state.down=true;CHECK(beyond(q,zone[k],0)==(mag>=release[k]));
   }
 }
 for(unsigned r=0;r<256;++r){
   const int a=(int)(((r<<8)|r))-32768;
   const int mapped=(int)(((float)(a+32768)/65535)*32767);
   CHECK(mapped==(int)(r*32767u/255u));
   const float q=axis(trigger((Sint16)mapped))/65535.f;
   trigger_state.down=false;CHECK(beyond(q,.4f,0)==(r>=115));
   trigger_state.down=true;CHECK(beyond(q,.4f,0)==(r>=101));
 }
 for(unsigned m=0;m<16;++m){
   int x=(int)(m&1)-(int)((m>>1)&1),y=(int)((m>>2)&1)-(int)((m>>3)&1);
   directions_for(directions[y+1][x+1]);
   CHECK(crosses[0]==(x<0)&&crosses[1]==(x>0)&&crosses[2]==(y<0)&&crosses[3]==(y>0));
 }
 printf("PASS %lu\n",checks);return 0;
}
'''
with out.open('x') as fp:fp.write(f)
