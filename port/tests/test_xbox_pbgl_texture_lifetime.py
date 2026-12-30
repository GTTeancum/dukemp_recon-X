#!/usr/bin/env python3
"""Exercise the exact generated two ordinary lifetime functions with synthetic slots.
No SDK, guest, game source/data, real video or copyrighted content."""
from pathlib import Path
import argparse,os,subprocess,tempfile
p=argparse.ArgumentParser();p.add_argument('pbgl',type=Path);a=p.parse_args()
root=Path(__file__).resolve().parents[1]
with tempfile.TemporaryDirectory() as t:
    t=Path(t);src=t/'texture.c'
    subprocess.run(['python3','-I',str(root/'tools/prepare_xbox_pbgl_texture_lifetime.py'),str(a.pbgl),str(src)],check=True)
    s=src.read_text()
    begin=s.index('GLboolean pbgl_tex_init(void)');end=s.index('/* GL FUNCTIONS BEGIN */',begin)
    exact=s[begin:end]
    c=r'''
#include <stdint.h>
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
typedef unsigned GLuint,GLboolean;
enum {GL_FALSE=0,GL_TRUE=1,GL_OUT_OF_MEMORY=0x505,GL_TEXTURE_2D=1,GL_RGBA,GL_RGBA8,GL_NEAREST,GL_REPEAT,TEX_ALLOC_STEP=16};
typedef struct {
    unsigned used,allocated,size;void *data;
    struct {unsigned basetarget,baseformat,format,mag_filter,min_filter,wrap_s,wrap_t,wrap_r,border;} gl;
} texture_t;
static texture_t *textures;
static GLuint tex_count,tex_cap;
static struct {void *shared_palette_mem; int shared_palette[8];} pbgl;
static unsigned frees,seen;
static unsigned payloads[8];
static unsigned fail_table,fail_default,error;
static void *test_calloc(size_t count,size_t size) {return fail_table?NULL:calloc(count,size);}
static void pbgl_set_error(unsigned e){error=e;}
static void tex_init(texture_t *t,unsigned dim,unsigned w,unsigned h,unsigned d,unsigned bpp) {assert(dim==2&&w==4&&h==4&&d==1&&bpp==4);t->size=w*h*bpp;}
static GLboolean tex_alloc(texture_t *t){if(fail_default)return GL_FALSE;t->allocated=1;t->data=&payloads[5];return GL_TRUE;}
static void tex_gl_to_nv(texture_t *t){assert(t->data&&t->allocated);}
#define calloc test_calloc
static void pbgl_mem_free(void *p) {
    int i=-1;for(int j=0;j<8;j++)if(p==&payloads[j])i=j;
    assert(i>=0 && !(seen&(1u<<i)));seen|=1u<<i;++frees;
}
''' + exact + r'''
int main(void) {
    assert(pbgl_tex_get_used_memory()==0);pbgl_tex_free();assert(!frees);
    fail_table=1;assert(!pbgl_tex_init()&&error==GL_OUT_OF_MEMORY&&!textures&&!tex_cap&&!tex_count);
    assert(!pbgl_tex_get_used_memory());pbgl_tex_free();assert(!frees);fail_table=0;
    fail_default=1;assert(!pbgl_tex_init()&&error==GL_OUT_OF_MEMORY&&!textures&&!tex_cap&&!tex_count);
    assert(!pbgl_tex_get_used_memory());pbgl_tex_free();assert(!frees);fail_default=0;
    tex_count=3;tex_cap=9;textures=calloc(tex_cap,sizeof(*textures));assert(textures);
    // default allocation exists but is not a generated user texture.
    textures[0]=(texture_t){.allocated=1,.size=64,.data=&payloads[0]};
    textures[2]=(texture_t){.used=1,.allocated=1,.size=262144,.data=&payloads[2]};
    textures[8]=(texture_t){.used=1,.allocated=1,.size=262144,.data=&payloads[3]};
    textures[5]=(texture_t){.used=1,.size=4096};
    pbgl.shared_palette_mem=&payloads[4];pbgl.shared_palette[0]=3;
    assert(pbgl_tex_get_used_memory()==524288u);
    assert(pbgl_tex_get_num()==3&&pbgl_tex_get_cap()==9);
    pbgl_tex_free();
    assert(frees==4&&seen==((1u<<0)|(1u<<2)|(1u<<3)|(1u<<4)));
    assert(!textures&&!tex_count&&!tex_cap&&!pbgl.shared_palette_mem&&!pbgl.shared_palette[0]);
    assert(pbgl_tex_get_used_memory()==0);
    pbgl_tex_free();assert(frees==4);
    // Fresh independent mode may allocate after close; no stale slot owner.
    assert(pbgl_tex_init()&&textures&&tex_count==1&&tex_cap==TEX_ALLOC_STEP);
    assert(pbgl_tex_get_used_memory()==0&&textures[0].data==&payloads[5]);
    pbgl_tex_free();assert(frees==5&&!tex_count&&!tex_cap);
    puts("PASS exact generated PBGL sparse user bytes, actual default slot/palette ownership, empty holes/unallocated slot, teardown/repeated teardown, table/default allocation failures and reopen");
}
'''
    code=t/'test.c';code.write_text(c)
    for opt in ('0','2'):
        exe=t/f'test-O{opt}'
        subprocess.run([os.environ.get('CC','cc'),'-std=c11','-O'+opt,'-Wall','-Wextra','-Werror','-fsanitize=undefined',str(code),'-o',str(exe)],check=True)
        subprocess.run([str(exe)],check=True)
