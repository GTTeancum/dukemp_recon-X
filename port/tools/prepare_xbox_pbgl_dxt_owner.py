#!/usr/bin/env python3
"""Extend the exact pinned staged texture owner, retaining its table/lifetime."""
import hashlib,pathlib,sys
if len(sys.argv)!=3:raise SystemExit('usage: prepare_xbox_pbgl_dxt_owner.py EXACT_STAGED_TEXTURE_C NEW_C')
src=pathlib.Path(sys.argv[1]);dst=pathlib.Path(sys.argv[2]);raw=src.read_bytes()
if hashlib.sha256(raw).hexdigest()!='69a77dc7bf24028ba337f593f3acfefa2a3872635b00fb8262117b136e80f148':raise SystemExit('unexpected staged PBGL owner')
s=raw.decode();inc=pathlib.Path(__file__).resolve().parents[1]/'platform/xbox_pbgl_dxt_owner.inc'
def edit(old,new):
 global s
 if s.count(old)!=1:raise SystemExit('nonunique DXT source seam: '+old[:100])
 s=s.replace(old,new)
edit('#include "texture.h"\n','#include "texture.h"\n#include "xbox_pbgl_dxt.h"\nstatic unsigned duke_dxt_bytes(unsigned fmt);\n')
edit('static inline GLuint intfmt_gl_to_nv(const GLenum glformat) {\n  switch (glformat) {','static inline GLuint intfmt_gl_to_nv(const GLenum glformat) {\n  switch (glformat) {\n    case DUKE_PBGL_DXT1: return NV097_SET_TEXTURE_FORMAT_COLOR_L_DXT1_A1R5G5B5;\n    case DUKE_PBGL_DXT3: return NV097_SET_TEXTURE_FORMAT_COLOR_L_DXT23_A8R8G8B8;\n    case DUKE_PBGL_DXT5: return NV097_SET_TEXTURE_FORMAT_COLOR_L_DXT45_A8R8G8B8;')
# Do not place compressed blocks in shared small texture slabs.
edit('if(!small_enabled||!small_id(t,&id)||t->dimensions!=2', 'if(!t->bytespp||!small_enabled||!small_id(t,&id)||t->dimensions!=2')
# Existing desktop GL entry points cannot treat compressed blocks as pixels.
edit('GL_API void glTexImage2D(GLenum target, GLint level, GLint intfmt, GLsizei width, GLsizei height, GLint border, GLenum fmt, GLenum type, const void *data) {','GL_API void glTexImage2D(GLenum target, GLint level, GLint intfmt, GLsizei width, GLsizei height, GLint border, GLenum fmt, GLenum type, const void *data) {\n  if(duke_dxt_bytes(intfmt)){pbgl_set_error(GL_INVALID_OPERATION);return;}')
edit('  if (!tex || !tex->allocated || tex->target != target) {\n    pbgl_set_error(GL_INVALID_OPERATION);\n    return;\n  }\n\n  // why is < 0 even allowed','  if (!tex || !tex->allocated || tex->target != target || duke_dxt_bytes(tex->gl.format)) {\n    pbgl_set_error(GL_INVALID_OPERATION);\n    return;\n  }\n\n  // why is < 0 even allowed')
edit('  if (!tex || tex->target != target || !tex->allocated || tex->mipcount <= level) {','  if (!tex || tex->target != target || !tex->allocated || tex->mipcount <= level || duke_dxt_bytes(tex->gl.format)) {')
# Reject the ordinary API on a live compressed owner as well as a compressed
# requested format. Do not let bytespp=0 reach the legacy pixel/realloc paths.
edit('  if (!tex) {\n    pbgl_set_error(GL_INVALID_OPERATION);\n    return;\n  }\n\n  // why is < 0 even allowed', '  if (!tex || (tex->allocated && duke_dxt_bytes(tex->gl.format))) {\n    pbgl_set_error(GL_INVALID_OPERATION);\n    return;\n  }\n\n  // why is < 0 even allowed')
edit('  if (!tex->allocated || tex->mipcount == 0) {','  if (!tex->allocated || tex->mipcount == 0 || duke_dxt_bytes(tex->gl.format)) {')
edit('      if(tex->data&&!small_dedicate(tex)){pbgl_set_error(GL_OUT_OF_MEMORY);return;}','      if(tex->allocated&&duke_dxt_bytes(tex->gl.format)){pbgl_set_error(GL_INVALID_OPERATION);return;}\n      if(tex->data&&!small_dedicate(tex)){pbgl_set_error(GL_OUT_OF_MEMORY);return;}')
# Do not expose the existing lossy/uncompressed auto-generation code on BC.
edit('    case GL_GENERATE_MIPMAP:            tex->gl.gen_mipmap = param; break;','    case GL_GENERATE_MIPMAP: if(param&&duke_dxt_bytes(tex->gl.format)){pbgl_set_error(GL_INVALID_OPERATION);return;}tex->gl.gen_mipmap = param; break;')
with dst.open('x') as f:f.write(s+'\n'+inc.read_text())
