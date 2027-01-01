from pathlib import Path
import hashlib,sys
if len(sys.argv)==4 and sys.argv[1]=="--display":
 source,out=map(Path,sys.argv[2:])
 s=source.read_text()
 assert hashlib.sha256(s.encode()).hexdigest() in ("37e2bd6fb0e7751af99624bbf413adf8b0ef6f0a30b0f9d0f0078dc4bd5979cf","ff68c59471bc9cc88f1d9b1f3b32da683b6b08463d549e6184e0878105de771e","e614991a2707a07deeebf5b86f2b6b65449480d73c77fefb71842d83820a1eac","834eb6d7714de78dfff38dd1dd4fac3d61500673c989b16273e29fa64412b2d6")
 a='    init_result = pbgl_init(1);'
 assert s.count(a)==1
 s=s.replace(a,'    if (!duke_pbgl_small_request(width==640&&height==480?1u:0u)) { init_result=-104; return false; }\n'+a,1)
 s='extern "C" int duke_pbgl_small_request(unsigned);\n'+s
 out.write_text(s)
 print(hashlib.sha256(s.encode()).hexdigest(),len(s))
 raise SystemExit(0)
if len(sys.argv)!=3: raise SystemExit("usage: generate.py INPUT OUTPUT | --display INPUT OUTPUT")
source,out=map(Path,sys.argv[1:])
s=source.read_text()
assert hashlib.sha256(s.encode()).hexdigest()=="94b901d89473f10710bd9489c7d0376c514e00d5e004974fa17915ece1c5b19d"
def once(a,b):
 global s
 assert s.count(a)==1,(a,s.count(a))
 s=s.replace(a,b,1)
a='/* Optional diagnostic for existing actual source GL names.'
once(a,'''enum { SMALL_PAGES=64 };
struct small_page {GLubyte *base;uint16_t used;uint8_t cls;uint16_t names[16];};
static struct small_page small_pages[SMALL_PAGES];
static unsigned small_enabled;
static unsigned small_count(uint16_t m){unsigned n=0;for(;m;m>>=1)n+=m&1u;return n;}
static int small_page_valid(const struct small_page*p){
 if(!p->base){if(p->used||p->cls)return 0;for(unsigned k=0;k<16;++k)if(p->names[k])return 0;return 1;}
 if(p->cls>3||((uintptr_t)p->base&4095u)||!p->used)return 0;
 unsigned n=4096u/(256u<<p->cls),mask=(1u<<n)-1u;
 if(p->used&~mask)return 0;
 for(unsigned k=0;k<16;++k)if(((p->used>>k)&1u)!=(p->names[k]!=0)||p->names[k]>4096u)return 0;
 return 1;
}
static int small_empty(void){for(unsigned j=0;j<SMALL_PAGES;++j){struct small_page*p=&small_pages[j];if(!small_page_valid(p)||p->base)return 0;}return 1;}
int duke_pbgl_small_request(unsigned e){if(e>1||textures||tex_cap||!small_empty())return 0;small_enabled=e;return 1;}
static int small_id(const texture_t*t,unsigned *id){uintptr_t a=(uintptr_t)t,b=(uintptr_t)textures;if(!textures||a<b||(a-b)%sizeof(texture_t)||(a-b)/sizeof(texture_t)>=tex_cap||(a-b)/sizeof(texture_t)>=4096u)return 0; *id=(unsigned)((a-b)/sizeof(texture_t));return 1;}
static int small_lookup(const texture_t*t,unsigned *page,unsigned *slot){uintptr_t a=(uintptr_t)t->data;if(!a)return 0;
 for(unsigned j=0;j<SMALL_PAGES;++j){struct small_page*p=&small_pages[j];uintptr_t b=(uintptr_t)p->base;if(!b||a<b||a-b>=4096u)continue;if(!small_page_valid(p))return -1;
 unsigned z=256u<<p->cls,k=(unsigned)(a-b)/z,id=0;if((a-b)%z||k>=4096u/z||!small_id(t,&id)||!(p->used&(1u<<k))||p->names[k]!=id+1u||!t->total||t->total>z)return -1;*page=j;*slot=k;return 1;}return 0;}
static GLubyte *tex_storage_alloc(texture_t*t){if(t->data)abort();unsigned id=0;if(!small_enabled||!small_id(t,&id)||t->dimensions!=2||t->palette.width||t->shared_palette||!t->total||t->total>2048u||(t->gl.baseformat!=GL_RGB&&t->gl.baseformat!=GL_RGBA))return pbgl_mem_alloc(t->total);
 unsigned cls=t->total<=256u?0:t->total<=512u?1:t->total<=1024u?2:3,z=256u<<cls,n=4096u/z,j=SMALL_PAGES,empty=SMALL_PAGES;
 for(unsigned i=0;i<SMALL_PAGES;++i){struct small_page*p=&small_pages[i];if(!small_page_valid(p))abort();if(!p->base){if(empty==SMALL_PAGES)empty=i;continue;}if(p->cls==cls&&small_count(p->used)<n){j=i;break;}}
 if(j==SMALL_PAGES){if(empty==SMALL_PAGES)return pbgl_mem_alloc(t->total);GLubyte*b=pbgl_mem_alloc(4096u);if(!b)return pbgl_mem_alloc(t->total);if(known_allocation_size(b,4096u)!=4096u){pbgl_mem_free(b);return NULL;}j=empty;small_pages[j].base=b;small_pages[j].cls=(uint8_t)cls;}
 struct small_page*p=&small_pages[j];for(unsigned k=0;k<n;++k)if(!(p->used&(1u<<k))){if(p->names[k])abort();p->used|=(uint16_t)(1u<<k);p->names[k]=(uint16_t)(id+1u);return p->base+k*z;}abort();return NULL;}
static void tex_storage_free(texture_t*t,int fence){if(!t->data)return;unsigned j=0,k=0;int f=small_lookup(t,&j,&k);if(f<0)abort();if(!f){pbgl_mem_free(t->data);return;}if(fence)glFinish();struct small_page*p=&small_pages[j];p->names[k]=0;p->used&=(uint16_t)~(1u<<k);if(!p->used){pbgl_mem_free(p->base);memset(p,0,sizeof(*p));}}
uint32_t duke_pbgl_owner_storage(GLuint id,uint32_t out[6]){if(!out||!textures||id>=tex_cap||tex_cap>4096u)return 0;const texture_t*t=textures+id;if((id&&!t->used)||!t->allocated||!t->data||!t->total||!t->size||t->size>t->total)return 0;
 unsigned j=0,k=0;int f=small_lookup(t,&j,&k);if(f<0)return 0;uint32_t a=f?known_allocation_size(small_pages[j].base,4096u):known_allocation_size(t->data,t->total);if(!a)return 0;
 out[0]=f?2u:1u;out[1]=f?j+1u:0u;out[2]=a;out[3]=f?(256u<<small_pages[j].cls):t->total;out[4]=f?small_count(small_pages[j].used):1u;out[5]=out[4]==1?a:0u;return 1;}
'''+a)
once("return known_allocation_size(t->data, t->total);","uint32_t o[6];return duke_pbgl_owner_storage(id,o)?o[2]:0u;")
once("tex->data = pbgl_mem_alloc(tex->total);","tex->data = tex_storage_alloc(tex);")
once("if (tex->data) pbgl_mem_free(tex->data);","if (tex->data) tex_storage_free(tex,1);")
once("pbgl_mem_free(tex->data);\n  tex->data = NULL;","tex_storage_free(tex,1);\n  tex->data = NULL;")
a="      pbgl_mem_free(tex->data);";assert s.count(a)==2;s=s.replace(a,"      tex_storage_free(tex,1);")
once("        pbgl_mem_free(textures[i].data);","        tex_storage_free(&textures[i],0);")
once("GLboolean pbgl_tex_init(void) {","GLboolean pbgl_tex_init(void) {\n  if(!small_empty())abort();")
once("  if (pbgl.shared_palette_mem) {\n    pbgl_mem_free","  if(!small_empty())abort();\n  if (pbgl.shared_palette_mem) {\n    pbgl_mem_free")
once("r.metadata_requested=tex_cap*(uint32_t)sizeof(texture_t);","r.metadata_requested=tex_cap*(uint32_t)sizeof(texture_t);\n        uint64_t seen_small=0;")
once("uint32_t actual=known_allocation_size(t->data,t->total);","unsigned page=0,slot=0;int f=small_lookup(t,&page,&slot);if(f<0){++r.invalids;continue;} uint32_t actual=f?known_allocation_size(small_pages[page].base,4096u):known_allocation_size(t->data,t->total); uint64_t bit=f?(UINT64_C(1)<<page):0;uint32_t charge=(f&&(seen_small&bit))?0u:actual;seen_small|=bit;")
once("r.physical>64u*1024u*1024u-actual","r.physical>64u*1024u*1024u-charge")
once("r.payload+=t->total;r.physical+=actual;","r.payload+=t->total;r.physical+=charge;")
once("r.small_payload+=t->total;r.small_physical+=actual;","r.small_payload+=t->total;r.small_physical+=charge;")
once("r.slack=r.physical-r.payload;","if(r.physical<r.payload)++r.invalids;else r.slack=r.physical-r.payload;")
# This detached owner always advertises version 2, even in its disabled A/B mode.
# Production's unselected owner remains entirely unmodified.
a='.magic={0x454b5544,0x534e4543,0x314c4758,0x54504352},.version=1,';assert s.count(a)==2;s=s.replace(a,a.replace('version=1','version=2'))
a='GL_API void glColorTableEXT('
once(a,'''static GLboolean small_dedicate(texture_t*t){unsigned j=0,k=0;int f=small_lookup(t,&j,&k);if(f<0)abort();if(!f)return GL_TRUE;if(!t->mipmax||t->mipmax>TEX_MAX_MIPS)return GL_FALSE;
 uint32_t ofs[TEX_MAX_MIPS];uintptr_t b=(uintptr_t)t->data;for(unsigned i=0;i<t->mipmax;++i){uintptr_t a=(uintptr_t)t->mips[i].data;if(a<b||a-b>t->total||t->mips[i].size>t->total-(a-b))return GL_FALSE;ofs[i]=(uint32_t)(a-b);}
 GLubyte*n=pbgl_mem_alloc(t->total);if(!n)return GL_FALSE;glFinish();pbgl_aligned_copy(n,t->data,t->total);tex_storage_free(t,0);t->data=n;
 for(unsigned i=0;i<t->mipmax;++i)t->mips[i].data=n+ofs[i];t->nv.addr=(GLuint)n&0x03ffffffu;census_texture_state(1);return GL_TRUE;}
'''+a)
once("      pal = &tex->palette;","      if(tex->data&&!small_dedicate(tex)){pbgl_set_error(GL_OUT_OF_MEMORY);return;}\n      pal = &tex->palette;")
out.write_text(s)
print(hashlib.sha256(s.encode()).hexdigest(),len(s))
