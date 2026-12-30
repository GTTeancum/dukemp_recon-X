#!/usr/bin/env python3
"""Standalone PBGL metadata growth qualification from pinned lifetime/census owner.
No game source, GPU contents, or production activation. Exact source copy only.
"""
import pathlib,sys,hashlib
SHA="95e0f4a7de435c08e85982c018e32a41618ed9ef788f63fe37ef2b32b12a9a94"
HEAD=b"""
/* Isolated metadata fixture can choose original 256 or compact 64 before
 * opening; production default is still exactly the original owner. */
static GLuint duke_metadata_step = TEX_ALLOC_STEP;
static uint32_t duke_metadata_grows,duke_metadata_moves;
uint32_t duke_pbgl_metadata_select(uint32_t capacity) {
  if(textures||tex_cap||(capacity!=64u&&capacity!=256u)) return 0;
  duke_metadata_step=capacity;
  duke_metadata_grows=duke_metadata_moves=0;
  return 1;
}
static bool duke_metadata_id(const texture_t *t, GLuint *id) {
  if(!t) {*id=0;return true;}
  uintptr_t at=(uintptr_t)t,base=(uintptr_t)textures;
  if(!textures||at<base||(at-base)%sizeof(texture_t)||
     (at-base)/sizeof(texture_t)>=tex_cap) return false;
  *id=(GLuint)((at-base)/sizeof(texture_t));
  return true;
}
uint32_t duke_pbgl_metadata_bound(uint32_t unit) {
  GLuint id=0;
  if(unit>=TEXUNIT_COUNT||!duke_metadata_id(pbgl.tex[unit].tex,&id)) return UINT32_MAX;
  return id;
}
uint32_t duke_pbgl_metadata_requested(void) {
  return textures&&tex_cap<=UINT32_MAX/sizeof(texture_t)?(uint32_t)(tex_cap*sizeof(texture_t)):0;
}
uint32_t duke_pbgl_metadata_growths(void) {return duke_metadata_grows;}
uint32_t duke_pbgl_metadata_moves(void) {return duke_metadata_moves;}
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
    const GLuint step=umax(duke_metadata_step,(GLuint)num);
    if(step>UINT32_MAX-tex_cap||(size_t)(tex_cap+step)>SIZE_MAX/sizeof(texture_t)) {
      pbgl_set_error(GL_OUT_OF_MEMORY);return;
    }
    GLuint ids[TEXUNIT_COUNT];
    bool was_bound[TEXUNIT_COUNT];
    for(GLuint u=0;u<TEXUNIT_COUNT;++u) {
      was_bound[u]=pbgl.tex[u].tex!=NULL;
      if(!duke_metadata_id(pbgl.tex[u].tex,&ids[u])) {
        pbgl_set_error(GL_INVALID_OPERATION);return;
      }
    }
    uintptr_t oldbase=(uintptr_t)textures;
    texture_t *newtex=realloc(textures,sizeof(texture_t)*(tex_cap+step));
    if(!newtex) {pbgl_set_error(GL_OUT_OF_MEMORY);return;}
    textures=newtex;
    // Only actual CPU metadata table pointers move; the texture data and GPU
    // resource ownership remain unchanged. Retain exact null/read identities.
    for(GLuint u=0;u<TEXUNIT_COUNT;++u)
      pbgl.tex[u].tex=was_bound[u]?&textures[ids[u]]:NULL;
    memset(&textures[tex_cap],0,step*sizeof(texture_t));
    tex_cap+=step;
    ++duke_metadata_grows;
    if((uintptr_t)textures!=oldbase)++duke_metadata_moves;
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
def generate(src, mode):
    if hashlib.sha256(src).hexdigest()!=SHA: raise ValueError("unexpected texture owner source")
    def once(a,b):
        nonlocal src
        if src.count(a)!=1: raise ValueError("ambiguous source anchor")
        src=src.replace(a,b)
    once(b"static GLuint tex_cap = 0;\n",b"static GLuint tex_cap = 0;\n"+HEAD)
    once(b"calloc(TEX_ALLOC_STEP, sizeof(texture_t))",b"calloc(duke_metadata_step, sizeof(texture_t))")
    once(b"tex_cap = TEX_ALLOC_STEP;",b"tex_cap = duke_metadata_step;")
    if mode=="candidate":
        a=src.index(b"GL_API void glGenTextures(GLsizei num, GLuint *out) {")
        b=src.index(b"GL_API void glDeleteTextures",a)
        src=src[:a]+NEW+src[b:]
    elif mode=="baseline":
        once(b"const GLuint step = umax(TEX_ALLOC_STEP, num);",b"const GLuint step = umax(duke_metadata_step, num);")
        once(b"    texture_t *newtex = realloc(textures, sizeof(texture_t) * (tex_cap + step));",b"    uintptr_t oldbase=(uintptr_t)textures;\n    texture_t *newtex = realloc(textures, sizeof(texture_t) * (tex_cap + step));")
        once(b"    textures = newtex;\n",b"    textures = newtex;\n    ++duke_metadata_grows;\n    if((uintptr_t)textures!=oldbase)++duke_metadata_moves;\n")
    else: raise ValueError("unknown fixture mode")
    return src
if __name__=="__main__":
    if len(sys.argv)!=4: raise SystemExit("usage: prepare_xbox_pbgl_metadata_probe.py EXACT_TEXTURE_C baseline|candidate NEW_PATH_OR_DASH")
    out=generate(pathlib.Path(sys.argv[1]).read_bytes(),sys.argv[2])
    if sys.argv[3]=="-":sys.stdout.buffer.write(out)
    else:
        with pathlib.Path(sys.argv[3]).open("xb") as f:f.write(out)
