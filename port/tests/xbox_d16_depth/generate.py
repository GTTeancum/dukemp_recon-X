import re,pathlib,sys
G=b'#if defined(DUKEMP_XBOX_DX8_D16_DEPTH) && DUKEMP_XBOX_DX8_D16_DEPTH\n'
def loc(s,off):
 assert off==0 or s[off-1:off]==b'\n'
 logical=1
 for line in s[:off].splitlines():
  m=re.fullmatch(rb'#line\s+(\d+)(?:\s+".*")?',line)
  logical=int(m.group(1)) if m else logical+1
 return logical
def mark(n):return b'#line '+str(n).encode()+b'\n'
def swap(s,a,b):
 assert s.count(a)==1,(a,s.count(a));off=s.index(a);end=off+len(a);assert a.endswith(b'\n') and b.endswith(b'\n')
 return s[:off]+G+b+b'#else\n'+mark(loc(s,off))+a+b'#endif\n'+mark(loc(s,end))+s[end:]
def insert(s,a,b):
 assert s.count(a)==1,(a,s.count(a));off=s.index(a)+len(a);assert a.endswith(b'\n') and b.endswith(b'\n')
 return s[:off]+G+b+b'#endif\n'+mark(loc(s,off))+s[off:]
inc=b'#include "duke_dx8_depth.h"\n'
zmax=b'#undef PBGL_Z_MAX\n#define PBGL_Z_MAX (duke_pbkit_depth_is_d16()?65535.0:16777215.0)\n'
def pbkit(s):
 s=insert(s,b'#include "pbkit.h"\n',inc)
 a=b'uint32_t duke_pbkit_color_count(void){return pb_running?pb_FrameBuffersCount:0u;}\n'
 s=insert(s,a,b'int duke_pbkit_depth_is_d16(void){return pb_running&&pb_DepthFmt==NV097_SET_SURFACE_FORMAT_ZETA_Z16;}\n')
 a=b'    d_active=d_request;d_live=0;dset(D_IDLE);d_index=UINT32_MAX;d_sent=d_queued=d_retired=d_close_vbl=d_close_dma=0;\n'
 b=b'    pb_DepthFmt=NV097_SET_SURFACE_FORMAT_ZETA_Z24S8;\n    if(d_request){VIDEO_MODE m=XVideoGetMode();\n        if(m.width==1280&&m.height==720){\n            if(m.bpp!=32||m.refresh!=60||pb_ColorFmt!=NV097_SET_SURFACE_FORMAT_COLOR_LE_A8R8G8B8)return -31;\n            pb_DepthFmt=NV097_SET_SURFACE_FORMAT_ZETA_Z16;\n        }\n    }\n'
 assert s.count(a)==1;off=s.index(a);s=s[:off]+G+b+b'#endif\n'+mark(loc(s,off))+s[off:]
 a=b'    int DepthBpp = 32;\n    assert(pb_DepthFmt == NV097_SET_SURFACE_FORMAT_ZETA_Z24S8);\n    pb_ZScale = (float)0xFFFFFF;\n'
 b=b'    int DepthBpp = 32;\n    if(pb_DepthFmt==NV097_SET_SURFACE_FORMAT_ZETA_Z16)DepthBpp=16;\n    else assert(pb_DepthFmt == NV097_SET_SURFACE_FORMAT_ZETA_Z24S8);\n    pb_ZScale=(float)(DepthBpp==16?0xFFFFu:0xFFFFFFu);\n'
 s=swap(s,a,b)
 a=b'        p=pb_push1(p,NV20_TCL_PRIMITIVE_3D_STENCIL_ENABLE,1);   //StencilEnable=TRUE\n'
 s=swap(s,a,b'        p=pb_push1(p,NV20_TCL_PRIMITIVE_3D_STENCIL_ENABLE,pb_DepthFmt==NV097_SET_SURFACE_FORMAT_ZETA_Z16?0u:1u);\n')
 a=b'    p=pb_push1(p,NV20_TCL_PRIMITIVE_3D_W_YUV_FPZ_FLAGS,0x00110001);\n'
 s=swap(s,a,b'    p=pb_push1(p,NV20_TCL_PRIMITIVE_3D_W_YUV_FPZ_FLAGS,pb_DepthFmt==NV097_SET_SURFACE_FORMAT_ZETA_Z16?0x00110000u:0x00110001u);\n')
 a=b'    *(p++)=0xffffff00;      //(depth<<8)|stencil\n'
 s=swap(s,a,b'    *(p++)=pb_DepthFmt==NV097_SET_SURFACE_FORMAT_ZETA_Z16?0xFFFFu:0xffffff00u;\n')
 a=b'    *(p++)=0x03;            //triggers the HW rectangle fill (only on D&S)\n'
 s=swap(s,a,b'    *(p++)=pb_DepthFmt==NV097_SET_SURFACE_FORMAT_ZETA_Z16?NV097_CLEAR_SURFACE_Z:0x03u;\n')
 a=b'            0x84000001          //DWORD tile_flags (0x04000000 for 32 bits)\n'
 s=swap(s,a,b'            pb_DepthFmt==NV097_SET_SURFACE_FORMAT_ZETA_Z16?0x80000001u:0x84000001u\n')
 a=b'  const DWORD depth=pb_DepthStencilAddr&0x03ffffffu;\n'
 st=s.index(b'  // The exact three existing allocation owners, checked before ordinary retirement.\n',s.index(a))
 en=s.index(b' } else\n#endif\n',st)
 old=s[st:en]
 new=old.replace(b'  // The exact three existing allocation owners, checked before ordinary retirement.\n',b'  duke_depth720_layout_t d16;\n  if(pb_DepthFmt!=NV097_SET_SURFACE_FORMAT_ZETA_Z16||!duke_depth720_layout(m.width,m.height,1u,&d16))return 0;\n')
 new=new.replace(b'pb_DepthStencilPitch!=5120',b'pb_DepthStencilPitch!=d16.pitch').replace(b'pb_DSSize!=surface',b'pb_DSSize!=d16.logical_bytes').replace(b'depth>0x04000000u-surface',b'depth>0x04000000u-d16.allocation_bytes').replace(b'depth+surface<=phys',b'depth+d16.allocation_bytes<=phys').replace(b'depth+surface<=base',b'depth+d16.allocation_bytes<=base').replace(b'MmQueryAllocationSize((PVOID)pb_DepthStencilAddr)!=surface',b'MmQueryAllocationSize((PVOID)pb_DepthStencilAddr)!=d16.allocation_bytes')
 assert new!=old
 s=swap(s,old,new)
 return s
def core(s):
 s=insert(s,b'#include "pbgl.h"\n',inc+zmax)
 a=b'#define PBGL_CTRL0 (NV097_SET_CONTROL0_TEXTURE_PERSPECTIVE_ENABLE | NV097_SET_CONTROL0_STENCIL_WRITE_ENABLE)\n'
 return swap(s,a,b'#define PBGL_CTRL0 (NV097_SET_CONTROL0_TEXTURE_PERSPECTIVE_ENABLE | (duke_pbkit_depth_is_d16()?0u:NV097_SET_CONTROL0_STENCIL_WRITE_ENABLE))\n')
def state(s):
 s=insert(s,b'#include "state.h"\n',inc+zmax)
 a=b'  pbgl.clear_zstencil = 0xFFFFFF00; // TODO: this assumes 24-bit z + 8-bit stencil\n'
 s=swap(s,a,b'  pbgl.clear_zstencil = duke_pbkit_depth_is_d16()?0xFFFFu:0xFFFFFF00u;\n')
 a=b'  if (pbgl.stencil.dirty) {\n'
 st=s.index(a);en=s.index(b'\n  }\n',st)+len(b'\n  }\n');old=s[st:en]
 new=old.replace(a,a+b'    if(duke_pbkit_depth_is_d16()){\n      p=push_command_boolean(p,NV097_SET_STENCIL_TEST_ENABLE,GL_FALSE);\n      pbgl.stencil.dirty=GL_FALSE;\n    } else {\n').replace(b'    pbgl.stencil.dirty = GL_FALSE;\n',b'    pbgl.stencil.dirty = GL_FALSE;\n    }\n')
 s=swap(s,old,new)
 s=insert(s,b'    case GL_STENCIL_TEST:\n',b'      if(value&&duke_pbkit_depth_is_d16()){pbgl_set_error(GL_INVALID_OPERATION);break;}\n')
 s=insert(s,b'GL_API void glClearDepth(GLclampd val) {\n',b'  if(duke_pbkit_depth_is_d16()){pbgl.clear_zstencil=duke_depth16_clear(val);return;}\n')
 for a in (b'GL_API void glClearStencil(GLint val) {\n',b'GL_API void glStencilFunc(GLenum func, GLint ref, GLuint mask) {\n',b'GL_API void glStencilMask(GLuint mask) {\n',b'GL_API void glStencilOp(GLenum sfail, GLenum zfail, GLenum zpass) {\n'):
  s=insert(s,a,b'  if(duke_pbkit_depth_is_d16()){pbgl_set_error(GL_INVALID_OPERATION);return;}\n')
 return s
def info(s):
 s=insert(s,b'#include "state.h"\n',inc)
 a=b'    case GL_DEPTH_BITS:                 *params = 24; break; // TODO: read from current video mode?\n'
 s=swap(s,a,b'    case GL_DEPTH_BITS:                 *params = duke_pbkit_depth_is_d16()?16:24; break;\n')
 a=b'    case GL_STENCIL_BITS:               *params = 8; break; // TODO: read from current video mode?\n'
 return swap(s,a,b'    case GL_STENCIL_BITS:               *params = duke_pbkit_depth_is_d16()?0:8; break;\n')
def misc(s):
 s=insert(s,b'#include "state.h"\n',inc)
 return insert(s,b'GL_API void glClear(GLbitfield mask) {\n',b'  if(duke_pbkit_depth_is_d16()&&(mask&GL_STENCIL_BUFFER_BIT)){pbgl_set_error(GL_INVALID_OPERATION);return;}\n')
def glsrc(s):
 a=b'        renderer->add_mode(mode.width, mode.height, 32, 24, 8, 0, mode.refresh, 0);\n'
 b=b'#if !defined(DUKEMP_XBOX_DUAL_COLOR_720P) || !DUKEMP_XBOX_DUAL_COLOR_720P\n#error "D16 requires the exact dual720 owner profile"\n#endif\n        const bool d16=mode.width==1280&&mode.height==720&&mode.refresh==60;\n        renderer->add_mode(mode.width, mode.height, 32, d16?16:24, d16?0:8, 0, mode.refresh, 0);\n'
 return swap(s,a,b)
def display(s):
 a=b'#include <string.h>\n';s=insert(s,a,inc+b'extern "C" uint32_t duke_pbkit_depth_allocation_bytes(void);\n')
 a=b'    GLenum error=glGetError();\n    if (!port_xbox_gl1_backbuffer(&frame) || frame.width != (uint32_t)width ||\n        frame.height != (uint32_t)height || error != GL_NO_ERROR) {\n'
 b=b'    GLenum error=glGetError();\n    const bool expect_d16=width==1280&&height==720;\n    GLint depth=-1,stencil=-1;\n    glGetIntegerv(GL_DEPTH_BITS,&depth);glGetIntegerv(GL_STENCIL_BITS,&stencil);\n    GLenum depth_error=glGetError();if(error==GL_NO_ERROR)error=depth_error;\n    bool depth_ok=(duke_pbkit_depth_is_d16()!=0)==expect_d16&&depth==(expect_d16?16:24)&&stencil==(expect_d16?0:8);\n    if(expect_d16){duke_depth720_layout_t d;depth_ok=depth_ok&&duke_depth720_layout(width,height,1u,&d)&&duke_pbkit_depth_allocation_bytes()==d.allocation_bytes;}\n    if (!port_xbox_gl1_backbuffer(&frame) || frame.width != (uint32_t)width ||\n        frame.height != (uint32_t)height || error != GL_NO_ERROR || !depth_ok) {\n'
 return swap(s,a,b)
if __name__ == '__main__':
    if len(sys.argv)!=4:
        raise SystemExit("usage: generate.py pbkit|core|state|info|misc|glsrc|display INPUT OUTPUT")
    funcs={'pbkit':pbkit,'core':core,'state':state,'info':info,'misc':misc,'glsrc':glsrc,'display':display}
    src=pathlib.Path(sys.argv[2]);out=pathlib.Path(sys.argv[3])
    if src.resolve()==out.resolve() or out.exists():raise SystemExit("new output path required")
    out.write_bytes(funcs[sys.argv[1]](src.read_bytes()))
