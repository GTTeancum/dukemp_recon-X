#!/usr/bin/env python3
"""Generate a private, clearly modified pinned MIT PBGL texture source copy.
Only correct proven sparse slot accounting and mode-teardown allocation scans.
Never adjust game source, GL upload/deletion behavior, or the pinned checkout."""
from pathlib import Path
import argparse, hashlib, subprocess, sys
PIN='017ab17c4530bf3e2ad446a50de9b18ea6011548'
SHA='4ab9380123d94495a5f6b34e8346f34c131e63ccaab9c8b2508e3078352d4bde'
def replace_once(s, old, new):
    if s.count(old)!=1: raise ValueError('exact pinned texture lifetime anchor missing or ambiguous')
    return s.replace(old,new,1)
def generate(source):
    if hashlib.sha256(source).hexdigest()!=SHA: raise ValueError('unexpected pinned texture.c sha256')
    s=source.decode('utf-8')
    s=replace_once(s,'''GLboolean pbgl_tex_init(void) {
  textures = calloc(TEX_ALLOC_STEP, sizeof(texture_t));''','''GLboolean pbgl_tex_init(void) {
  // The capacity scan requires a well-defined empty owner even if open fails.
  tex_count = 0;
  tex_cap = 0;
  textures = calloc(TEX_ALLOC_STEP, sizeof(texture_t));''')
    s=replace_once(s,'''  if (!tex_alloc(&textures[0])) {
    free(textures);
    pbgl_set_error(GL_OUT_OF_MEMORY);
    return GL_FALSE;
  }''','''  if (!tex_alloc(&textures[0])) {
    free(textures);
    textures = NULL;
    tex_count = 0;
    tex_cap = 0;
    pbgl_set_error(GL_OUT_OF_MEMORY);
    return GL_FALSE;
  }''')
    s=replace_once(s,'''void pbgl_tex_free(void) {
  for (GLuint i = 0; i < tex_count; ++i) {
    if (textures[i].used)
      pbgl_mem_free(textures[i].data);
  }''','''void pbgl_tex_free(void) {
  // Live names can be sparse. The default texture also owns an allocation
  // even though it is not a user-generated (used) texture name.
  if (textures) {
    for (GLuint i = 0; i < tex_cap; ++i) {
      if (textures[i].data) {
        pbgl_mem_free(textures[i].data);
        textures[i].data = NULL;
      }
    }
  }''')
    s=replace_once(s,'''  free(textures);
  textures = NULL;
}

GLuint pbgl_tex_get_cap''','''  free(textures);
  textures = NULL;
  tex_count = 0;
  tex_cap = 0;
}

GLuint pbgl_tex_get_cap''')
    s=replace_once(s,'''GLuint pbgl_tex_get_used_memory(void) {
  GLuint size = 0;
  for (GLuint i = 0; i < tex_count; ++i) {''','''GLuint pbgl_tex_get_used_memory(void) {
  GLuint size = 0;
  // Count actual live allocated user textures across the complete namespace.
  // Preserve its original predicate (not default/driver scratch bytes).
  if (!textures) return 0;
  for (GLuint i = 0; i < tex_cap; ++i) {''')
    return ('// Private modified PBGL texture.c; original pinned MIT dependency retained.\n'
            '// Altered only for sparse-slot accounting and allocation release.\n'+s).encode('utf-8')
def main():
    p=argparse.ArgumentParser();p.add_argument('pbgl',type=Path);p.add_argument('out',type=Path);a=p.parse_args()
    root=a.pbgl.resolve(strict=True);out=a.out.resolve()
    if root==out or root in out.parents: raise ValueError('output must not be inside the pinned dependency checkout')
    if out.exists(): raise ValueError('output already exists')
    head=subprocess.check_output(['git','-C',str(root),'rev-parse','HEAD'],text=True).strip()
    if head!=PIN: raise ValueError('unexpected pinned PBGL revision')
    source=(root/'src/texture.c').read_bytes();result=generate(source)
    with out.open('xb') as f: f.write(result)
    print('PBGL private modified source sha256',hashlib.sha256(result).hexdigest())
if __name__=='__main__':
    try:main()
    except (OSError,ValueError,subprocess.CalledProcessError) as e:
        print(str(e),file=sys.stderr);raise SystemExit(1)
