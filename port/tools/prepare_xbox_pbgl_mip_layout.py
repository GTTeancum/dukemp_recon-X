#!/usr/bin/env python3
"""Optional canonical mip metadata owner; exact published input only."""
import hashlib,pathlib,sys

HEADER_SHA="1e265cacec3c31c4214253e2954595023c929dae01c1c25894b9484a73442319"
OWNER_SHA="8fe713c8019b41a475ee8e9174d90fd44a12f735df9d4d5716754e2dc71b6cdf"

def pin(p,sha):
 raw=pathlib.Path(p).read_bytes()
 if hashlib.sha256(raw).hexdigest()!=sha:raise ValueError("unexpected pinned input "+str(p))
 return raw.decode()

def once(s,a,b):
 if s.count(a)!=1:raise ValueError("nonunique source seam "+a[:100])
 return s.replace(a,b,1)

def segment(s,start,end,fn):
 a=s.index(start);b=s.index(end,a+len(start))
 return s[:a]+fn(s[a:b])+s[b:]

def generate(h,s):
 h=once(h,"  mipmap_t mips[TEX_MAX_MIPS];\n","")
 s=once(s,'#include "texture.h"\n','#include "texture.h"\n#include "duke_mip_layout.h"\n_Static_assert(sizeof(texture_t)==148 && offsetof(texture_t,data)==144,"compact PBGL metadata ABI");\n')
 s=once(s,"static void tex_build_mips(texture_t *tex, GLubyte *data, const GLboolean in_place) {",r"""/* Return an ordinary, checked value view of a live extent. No extra owner. */
static GLboolean duke_tex_mip(const texture_t *t,GLuint level,mipmap_t *out) {
  duke_mip_layout_t q;
  if (!t||!out||!t->allocated||!t->data||t->dimensions!=2||t->depth!=1)return GL_FALSE;
  unsigned block=duke_dxt_bytes(t->gl.format);
  if ((block&&t->bytespp)||(!block&&!t->bytespp))return GL_FALSE;
  if (!duke_mip_layout(t->width,t->height,t->mipmax,level,block?block:t->bytespp,block!=0,&q)||
      q.total!=t->size||t->size>t->total||q.offset>t->size||q.bytes>t->size-q.offset||
      (uintptr_t)t->data>(uintptr_t)-1-q.offset)return GL_FALSE;
  *out=(mipmap_t){t->data+q.offset,q.width,q.height,q.bytes,q.pitch};
  return GL_TRUE;
}

static void tex_build_mips(texture_t *tex, GLubyte *data, const GLboolean in_place) {""")
 def build_mips(x):
  x=once(x,"    const GLuint bytespp = tex->bytespp;",r"""    mipmap_t mip,prev;
    if(!level||!duke_tex_mip(tex,level,&mip)||!duke_tex_mip(tex,level-1,&prev)){
      if(!in_place)free(buf);pbgl_set_error(GL_INVALID_OPERATION);return;
    }
    const GLuint bytespp = tex->bytespp;""")
  return x.replace("tex->mips[level].","mip.").replace("tex->mips[level - 1].","prev.")
 s=segment(s,"static void tex_build_mips(","static void tex_store_palette(",build_mips)
 def store(x):
  x=once(x,"  GLubyte *out = (GLubyte *)tex->mips[level].data;",r"""  mipmap_t mip;
  if(!duke_tex_mip(tex,level,&mip)){pbgl_set_error(GL_INVALID_OPERATION);return;}
  GLubyte *out = mip.data;""")
  return x.replace("tex->mips[level].","mip.")
 s=segment(s,"static void tex_store(texture_t","static inline void tex_init(",store)
 a=s.index("  if (tex->mipmap && (tex->width > 1 || tex->height > 1)) {",s.index("static GLboolean tex_alloc("))
 b=s.index("  const GLuint palsize = tex->palette.width * PAL_BYTESPP;",a)
 s=s[:a]+r"""  GLuint levels=1;
  if(tex->mipmap){GLuint largest=umax(tex->width,tex->height);while(largest>1){largest>>=1;++levels;}}
  duke_mip_layout_t chain;
  if(!duke_mip_layout(tex->width,tex->height,levels,0,tex->bytespp,0,&chain)){
    pbgl_set_error(GL_INVALID_VALUE);return GL_FALSE;
  }
  tex->size=chain.total;tex->mipmax=levels;

"""+s[b:]
 s=once(s,"  // turn miplevel offsets into pointers\n  for (GLuint i = 0; i < tex->mipmax; ++i)\n    tex->mips[i].data += (GLuint)tex->data;\n\n","")
 s=once(s,"  const GLuint oldsize = tex->mips[0].size;",r"""  mipmap_t oldbase;
  if(!duke_tex_mip(tex,0,&oldbase))return GL_FALSE;
  const GLuint oldsize = oldbase.size;""")
 s=once(s,r"""      } else if (intfmt != tex->gl.format || width != tex->mips[level].width || height != tex->mips[level].height) {
        // incorrect size or format for this miplevel
        pbgl_set_error(GL_INVALID_VALUE);
        return;
      }""",r"""      } else {
        mipmap_t mip;
        if(!duke_tex_mip(tex,level,&mip)){pbgl_set_error(GL_INVALID_OPERATION);return;}
        if(intfmt != tex->gl.format || width != mip.width || height != mip.height) {
          // incorrect size or format for this miplevel
          pbgl_set_error(GL_INVALID_VALUE);
          return;
        }
      }""")
 s=once(s,r"""  // TODO: take border into account for xoff and yoff
  if (xoff < 0 || yoff < 0 || xoff + width > tex->mips[level].width || yoff + height > tex->mips[level].height) {
    pbgl_set_error(GL_INVALID_VALUE);
    return;
  }""",r"""  // TODO: take border into account for xoff and yoff
  // No address is derived for an unallocated level. Preserve the ordinary
  // zero-descriptor behavior for an out-of-capacity, empty request.
  if((GLuint)level>=tex->mipmax){
    if(xoff||yoff||width||height)pbgl_set_error(GL_INVALID_VALUE);
    return;
  }
  mipmap_t mip;
  if(!duke_tex_mip(tex,level,&mip)){pbgl_set_error(GL_INVALID_OPERATION);return;}
  if(xoff<0||yoff<0||(GLuint)xoff>mip.width||(GLuint)yoff>mip.height||
      (GLuint)width>mip.width-(GLuint)xoff||(GLuint)height>mip.height-(GLuint)yoff){
    pbgl_set_error(GL_INVALID_VALUE);
    return;
  }""")
 s=once(s,r""" uint32_t ofs[TEX_MAX_MIPS];uintptr_t b=(uintptr_t)t->data;for(unsigned i=0;i<t->mipmax;++i){uintptr_t a=(uintptr_t)t->mips[i].data;if(a<b||a-b>t->total||t->mips[i].size>t->total-(a-b))return GL_FALSE;ofs[i]=(uint32_t)(a-b);}""",r""" for(unsigned i=0;i<t->mipmax;++i){mipmap_t mip;if(!duke_tex_mip(t,i,&mip))return GL_FALSE;}""")
 s=once(s," for(unsigned i=0;i<t->mipmax;++i)t->mips[i].data=n+ofs[i];t->nv.addr=", " t->nv.addr=")
 def gen_mips(x):
  x=once(x,"  GLubyte *tmp = malloc(tex->mips[level].size);",r"""  mipmap_t mip;
  if(!duke_tex_mip(tex,level,&mip)){pbgl_set_error(GL_INVALID_OPERATION);return;}
  GLubyte *tmp = malloc(mip.size);""")
  return x.replace("tex->mips[level].","mip.")
 s=segment(s,"// unswizzle texture data","// build mips in place",gen_mips)
 def get_image(x):
  x=once(x,"    unswizzle_rect(tex->mips[level].data,",r"""    mipmap_t mip;
    if(level<0||!duke_tex_mip(tex,(GLuint)level,&mip)){pbgl_set_error(GL_INVALID_OPERATION);return;}
    unswizzle_rect(mip.data,""")
  return x.replace("tex->mips[level].","mip.")
 s=segment(s,"GL_API void glGetTexImage(","/* Appended only",get_image)
 s=once(s,r""" unsigned offset[TEX_MAX_MIPS];
 for(unsigned i=0;i<levels;++i){mipmap_t*m=t->mips+i;m->width=w;m->height=h;m->pitch=((w+3u)/4u)*block;m->size=m->pitch*((h+3u)/4u);offset[i]=t->size;t->size+=m->size;w=w>1u?w/2u:1u;h=h>1u?h/2u:1u;}
 t->pitch=t->mips[0].pitch;t->zpitch=t->mips[0].size;t->total=t->size;""",r""" duke_mip_layout_t chain;
 if(!duke_mip_layout(w,h,levels,0,block,1,&chain))return GL_INVALID_VALUE;
 t->size=chain.total;t->pitch=chain.pitch;t->zpitch=chain.bytes;t->total=t->size;""")
 s=once(s," for(unsigned i=0;i<levels;++i)t->mips[i].data=t->data+offset[i];\n","")
 old=" mipmap_t*m=t->mips+level;"
 if s.count(old)!=3:raise ValueError("unexpected DXT value views")
 # Upload/update return GL errors, info returns false.
 s=s.replace(old," mipmap_t mip;if(!duke_tex_mip(t,level,&mip))return GL_INVALID_OPERATION;mipmap_t*m=&mip;",2)
 s=once(s,old," mipmap_t mip;if(!duke_tex_mip(t,level,&mip))return 0;mipmap_t*m=&mip;")
 if "->mips" in s or "mips[TEX_MAX_MIPS]" in h:raise ValueError("unconverted mip table use")
 return h,s

if __name__=="__main__":
 if len(sys.argv)!=5:raise SystemExit("usage: prepare_xbox_pbgl_mip_layout.py EXACT_DXT_C PBGL_TEXTURE_H NEW_C NEW_H")
 h,s=generate(pin(sys.argv[2],HEADER_SHA),pin(sys.argv[1],OWNER_SHA))
 # Destinations must be fresh private copies, never upstream files.
 with pathlib.Path(sys.argv[3]).open("x") as f:f.write(s)
 with pathlib.Path(sys.argv[4]).open("x") as f:f.write(h)
