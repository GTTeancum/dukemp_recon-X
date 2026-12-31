#!/usr/bin/env python3
"""Append one optional checked indexed-range owner to exact pinned PBGL array.c."""
import hashlib,pathlib,sys
if len(sys.argv)!=3: raise SystemExit("usage: prepare_xbox_pbgl_index_range.py PBGL_ARRAY_C NEW_C")
p=pathlib.Path(sys.argv[1]);s=p.read_bytes()
assert hashlib.sha256(s).hexdigest()=="baf6667e6ae06eb4ae5aefa22cfd5d1b67f2d1c58b2a8afc05c75b23b274f28f"
s+=b'''
#include "xbox_gl1_index_span.h"
void duke_pbgl_draw_elements16_range(GLenum prim,GLsizei count,const void *indices,GLuint first,GLuint span) {
  duke_gl1_index_span_t actual;
  if (pbgl.imm.active) {pbgl_set_error(GL_INVALID_OPERATION);return;}
  if (prim >= 0xA) {pbgl_set_error(GL_INVALID_ENUM);return;}
  if (count <= 0 || !duke_gl1_index_span(indices,(uint32_t)count,&actual) || actual.first!=first || actual.count!=span) {pbgl_set_error(GL_INVALID_VALUE);return;}
  const unsigned char *elements=(const unsigned char*)indices;
  pbgl_state_flush();pbgl_array_flush_all();
  GLuint *p=pb_begin();p=push_command_parameter(p,NV097_SET_BEGIN_END,prim+1);
  const GLuint pair_count=(GLuint)count/2;GLuint i=0;
  while(i<pair_count){
    pb_end(p);p=pb_begin();const GLuint batch_pair_count=umin(pair_count-i,ARRAY_MAX_BATCH);
    p=push_command(p,0x40000000|NV097_ARRAY_ELEMENT16,batch_pair_count);
    for(GLuint j=0;j<batch_pair_count;++j){GLuint x=duke_gl1_index16(elements,2u*(i+j))-first;GLuint y=duke_gl1_index16(elements,2u*(i+j)+1u)-first;*p++=x|(y<<16);}
    i+=batch_pair_count;
  }
  if(count&1){const GLuint index=duke_gl1_index16(elements,(GLuint)count-1u)-first;p=push_elements32(p,&index,1);}
  p=push_command_parameter(p,NV097_SET_BEGIN_END,NV097_SET_BEGIN_END_OP_END);pb_end(p);
}
'''
with pathlib.Path(sys.argv[2]).open("xb") as f:f.write(s)
print("generated array owner SHA256",hashlib.sha256(s).hexdigest())
