#!/usr/bin/env python3
"""Prepare clean pinned PBGL ordinary metadata growth owner.
No fixture exports, counters, game edits or SDK checkout mutation.
Apply only after actual standalone metadata move/rebase qualification.
"""
import pathlib,sys,hashlib
SHA={
 "lifetime":"acfe3cf2eeba68b9766c76d86ef1cde38e80484d0a445926024fe0f864c579d8",
 "census":"95e0f4a7de435c08e85982c018e32a41618ed9ef788f63fe37ef2b32b12a9a94",
}
HEAD=b"""
/* Bound unit pointers refer only to this live CPU metadata table. GPU backing
 * allocations and other source state do not move with this table. */
static bool metadata_bound_index(const texture_t *t, GLuint *id) {
  if(!t) {*id=0;return true;}
  uintptr_t at=(uintptr_t)t,base=(uintptr_t)textures;
  if(!textures||at<base||(at-base)%sizeof(texture_t)||
     (at-base)/sizeof(texture_t)>=tex_cap) return false;
  *id=(GLuint)((at-base)/sizeof(texture_t));
  return true;
}
"""
NEW=b"""GL_API void glGenTextures(GLsizei num, GLuint *out) {
  if(num<0||(num&&!out)) {pbgl_set_error(GL_INVALID_VALUE);return;}
  if(!num)return;
  if(!textures||!tex_cap||tex_count>UINT32_MAX-(GLuint)num) {
    pbgl_set_error(GL_OUT_OF_MEMORY);return;
  }
  // Reserve capacity before touching any free slots or caller output.
  GLuint available=0;
  for(GLuint tid=1;tid<tex_cap;++tid)
    if(!textures[tid].used)++available;
  if(available<(GLuint)num) {
    const GLuint step=umax(TEX_ALLOC_STEP,(GLuint)num);
    if(step>UINT32_MAX-tex_cap||(size_t)(tex_cap+step)>SIZE_MAX/sizeof(texture_t)) {
      pbgl_set_error(GL_OUT_OF_MEMORY);return;
    }
    GLuint ids[TEXUNIT_COUNT];
    bool was_bound[TEXUNIT_COUNT];
    for(GLuint u=0;u<TEXUNIT_COUNT;++u) {
      was_bound[u]=pbgl.tex[u].tex!=NULL;
      if(!metadata_bound_index(pbgl.tex[u].tex,&ids[u])) {
        pbgl_set_error(GL_INVALID_OPERATION);return;
      }
    }
    texture_t *newtex=realloc(textures,sizeof(texture_t)*(tex_cap+step));
    if(!newtex) {pbgl_set_error(GL_OUT_OF_MEMORY);return;}
    textures=newtex;
    // Only actual CPU metadata table pointers move; the texture data and GPU
    // resource ownership remain unchanged. Retain exact null/read identities.
    for(GLuint u=0;u<TEXUNIT_COUNT;++u)
      pbgl.tex[u].tex=was_bound[u]?&textures[ids[u]]:NULL;
    memset(&textures[tex_cap],0,step*sizeof(texture_t));
    tex_cap+=step;
  }
  GLsizei cnt=0;
  for(GLuint tid=1;tid<tex_cap&&cnt<num;++tid) {
    if(!textures[tid].used) {
      out[cnt++]=tid;
      textures[tid].used=GL_TRUE;
      textures[tid].gl=textures[0].gl;
    }
  }
  tex_count+=(GLuint)num;
}

"""
def generate(src, owner, step):
    if owner not in SHA or hashlib.sha256(src).hexdigest()!=SHA[owner]:
        raise ValueError("unexpected exact texture owner source")
    if step not in (64,256):raise ValueError("unsupported texture metadata growth step")
    def once(a,b):
        nonlocal src
        if src.count(a)!=1:raise ValueError("ambiguous metadata growth anchor")
        src=src.replace(a,b,1)
    if b"#include <stdint.h>\n" not in src:
        once(b"#include <limits.h>\n",b"#include <limits.h>\n#include <stdint.h>\n")
    if b"#include <stdbool.h>\n" not in src:
        once(b"#include <stdint.h>\n",b"#include <stdint.h>\n#include <stdbool.h>\n")
    if step==64:once(b"#define TEX_ALLOC_STEP 256\n",b"#define TEX_ALLOC_STEP 64\n")
    once(b"static GLuint tex_cap = 0;\n",b"static GLuint tex_cap = 0;\n"+HEAD)
    a=b"GL_API void glGenTextures(GLsizei num, GLuint *out) {"
    b=b"GL_API void glDeleteTextures"
    if src.count(a)!=1 or src.count(b)!=1:raise ValueError("unexpected name API anchors")
    i=src.index(a);j=src.index(b,i)
    return src[:i]+NEW+src[j:]
if __name__=="__main__":
    if len(sys.argv)!=5 or sys.argv[3] not in ("64","256"):
        raise SystemExit("usage: prepare_xbox_pbgl_metadata_growth.py EXACT_OWNER_C lifetime|census 64|256 NEW_PATH_OR_DASH")
    out=generate(pathlib.Path(sys.argv[1]).read_bytes(),sys.argv[2],int(sys.argv[3]))
    if sys.argv[4]=="-":sys.stdout.buffer.write(out)
    else:
        with pathlib.Path(sys.argv[4]).open("xb") as f:f.write(out)
