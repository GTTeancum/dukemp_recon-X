#!/usr/bin/env python3
"""Test-only PBGL named texture owner census; no game, texture bytes, or heap walk."""
import hashlib,pathlib,sys
if len(sys.argv)!=3:
    raise SystemExit("usage: prepare_xbox_pbgl_texture_census.py EXACT_LIFETIME_TEXTURE_C NEW_OUT_C_OR_DASH")
src=pathlib.Path(sys.argv[1]).read_bytes()
if hashlib.sha256(src).hexdigest()!="acfe3cf2eeba68b9766c76d86ef1cde38e80484d0a445926024fe0f864c579d8":
    raise SystemExit("unexpected exact qualified PBGL texture owner")
def once(old,new):
    global src
    if src.count(old)!=1: raise SystemExit("unexpected PBGL census source anchor")
    src=src.replace(old,new)
once(b"#include <limits.h>\n",b"#include <limits.h>\n#include <stdint.h>\n#include <xboxkrnl/xboxkrnl.h>\n")
once(b"static GLuint tex_cap = 0;\n",b"""static GLuint tex_cap = 0;

/* DukeMP optional diagnostic. The only queried bases are actual private
 * table-owned allocations from pbgl_mem_alloc in this exact source.
 * No scan of arbitrary memory, texture content, or source asset data. */
struct duke_pbgl_census_t {
    uint32_t magic[4],version,size,sequence,event,status,capacity,current_names,
        live_allocs,user_allocs,default_allocs,default_payload,default_physical,
        payload,physical,slack,palette_allocs,small_count,small_payload,small_physical,
        classes[4],small_ideal,shared_payload,shared_physical,metadata_requested,
        free_pages,max_payload,invalids,observations,sample_event_count,event_count,
        alloc_events,free_events,palette_alloc_events,palette_free_events,latest_event;
};
_Static_assert(sizeof(struct duke_pbgl_census_t)==168,"texture census receipt");
__attribute__((aligned(16))) volatile struct duke_pbgl_census_t duke_xbox_texture_census={
    .magic={0x454b5544,0x534e4543,0x314c4758,0x54504352},.version=1,
    .size=sizeof(struct duke_pbgl_census_t)
};
static uint32_t census_sequence,census_observations,census_events;
static uint32_t census_alloc_events,census_free_events,census_palette_alloc_events,census_palette_free_events;
static uint32_t known_allocation_size(const void *base,uint32_t requested)
{
    /* Exact unslabbed PBGL owner provides the original contiguous base.
     * Native prior qualification established 4096-byte allocation units. */
    if(!base||!requested||requested>64u*1024u*1024u||
       ((uintptr_t)base&4095u)) return 0;
    SIZE_T actual=MmQueryAllocationSize((PVOID)base);
    if(actual<requested||actual>64u*1024u*1024u||(actual&4095u)) return 0;
    return (uint32_t)actual;
}
static void census_texture_state(uint32_t event)
{
    ++census_events;
    if(event==1||event==6) ++census_alloc_events;
    if(event==2||event==3) ++census_free_events;
    if(event==4) ++census_palette_alloc_events;
    bool sample=event>=4u || (event==1u&&(census_alloc_events==1u||!(census_alloc_events&7u))) ||
       ((event==2u||event==3u)&&(census_free_events==1u||!(census_free_events&7u)));
    if(!sample) {
        __atomic_store_n(&duke_xbox_texture_census.sequence,++census_sequence,__ATOMIC_SEQ_CST);
        duke_xbox_texture_census.event_count=census_events;
        duke_xbox_texture_census.alloc_events=census_alloc_events;
        duke_xbox_texture_census.free_events=census_free_events;
        duke_xbox_texture_census.palette_alloc_events=census_palette_alloc_events;
        duke_xbox_texture_census.palette_free_events=census_palette_free_events;
        duke_xbox_texture_census.latest_event=event;
        __atomic_store_n(&duke_xbox_texture_census.sequence,++census_sequence,__ATOMIC_RELEASE);
        return;
    }
    struct duke_pbgl_census_t r={
        .magic={0x454b5544,0x534e4543,0x314c4758,0x54504352},.version=1,
        .size=sizeof(struct duke_pbgl_census_t),.event=event,.status=1,
        .capacity=tex_cap,.observations=++census_observations,
        .sample_event_count=census_events,.event_count=census_events,
        .alloc_events=census_alloc_events,.free_events=census_free_events,
        .palette_alloc_events=census_palette_alloc_events,.palette_free_events=census_palette_free_events,
        .latest_event=event
    };
    if((!textures&&tex_cap)||tex_cap>4096u) {
        ++r.invalids;
    } else if(textures) {
        r.metadata_requested=tex_cap*(uint32_t)sizeof(texture_t);
        for(GLuint i=0;i<tex_cap;++i) {
            const texture_t *t=&textures[i];
            if(t->used) ++r.current_names;
            if(!t->data) continue;
            ++r.live_allocs;
            if(i) ++r.user_allocs; else ++r.default_allocs;
            if(!t->allocated||!t->total||t->size>t->total) {
                ++r.invalids; continue;
            }
            uint32_t actual=known_allocation_size(t->data,t->total);
            if(!actual||r.physical>64u*1024u*1024u-actual||
               r.payload>64u*1024u*1024u-t->total) {
                ++r.invalids; continue;
            }
            r.payload+=t->total;r.physical+=actual;
            if(!i) { r.default_payload=t->total;r.default_physical=actual; }
            if(t->total>r.max_payload) r.max_payload=t->total;
            if(t->palette.width||t->shared_palette) ++r.palette_allocs;
            if(!t->palette.width&&!t->shared_palette&&t->size==t->total&&t->total<=2048u) {
                unsigned c=t->total<=256u?0:t->total<=512u?1:t->total<=1024u?2:3;
                ++r.classes[c];++r.small_count;
                r.small_payload+=t->total;r.small_physical+=actual;
            }
        }
    }
    if(pbgl.shared_palette_mem) {
        r.shared_payload=PAL_MAX_WIDTH*PAL_BYTESPP*PAL_SHARED_COUNT;
        r.shared_physical=known_allocation_size(pbgl.shared_palette_mem,r.shared_payload);
        if(!r.shared_physical) ++r.invalids;
    }
    r.slack=r.physical-r.payload;
    for(unsigned c=0;c<4;++c) {
        uint32_t slots=4096u/(256u<<c);
        r.small_ideal+=((r.classes[c]+slots-1u)/slots)*4096u;
    }
    MM_STATISTICS stats={0};
    stats.Length=sizeof(stats);
    if(NT_SUCCESS(MmQueryStatistics(&stats))&&stats.TotalPhysicalPages&&stats.AvailablePages<=stats.TotalPhysicalPages)
        r.free_pages=stats.AvailablePages;
    else ++r.invalids;
    if(r.invalids) r.status=2;
    __atomic_store_n(&duke_xbox_texture_census.sequence,++census_sequence,__ATOMIC_SEQ_CST);
    /* All stored fields are uint32_t; copy object representation after
     * sequence, never overwrite the sequence during publication. */
    const unsigned char *src=(const unsigned char *)&r+7u*sizeof(uint32_t);
    volatile unsigned char *dst=(volatile unsigned char *)&duke_xbox_texture_census+7u*sizeof(uint32_t);
    for(unsigned i=0;i<sizeof(r)-7u*sizeof(uint32_t);++i) dst[i]=src[i];
    __atomic_store_n(&duke_xbox_texture_census.sequence,++census_sequence,__ATOMIC_RELEASE);
}
""")
once(b"""  tex->allocated = GL_TRUE;

  return GL_TRUE;""",b"""  tex->allocated = GL_TRUE;
  census_texture_state(tex==textures?6u:1u);

  return GL_TRUE;""")
once(b"""  if (tex->data) pbgl_mem_free(tex->data);
  memset(tex, 0, sizeof(*tex));""",b"""  GLboolean had_data=tex->data!=NULL;
  if (tex->data) pbgl_mem_free(tex->data);
  memset(tex, 0, sizeof(*tex));
  if(had_data) census_texture_state(2);""")
once(b"""  pbgl_mem_free(tex->data);
  tex->data = NULL;
  if (!tex_alloc(tex))""",b"""  pbgl_mem_free(tex->data);
  tex->data = NULL;
  census_texture_state(3);
  if (!tex_alloc(tex))""")
once(b"""  for (GLuint i = 0; i < PAL_SHARED_COUNT; ++i, ++pal, ofs += PAL_MAX_WIDTH * PAL_BYTESPP)
    pal->data = pbgl.shared_palette_mem + ofs;
  return GL_TRUE;""",b"""  for (GLuint i = 0; i < PAL_SHARED_COUNT; ++i, ++pal, ofs += PAL_MAX_WIDTH * PAL_BYTESPP)
    pal->data = pbgl.shared_palette_mem + ofs;
  census_texture_state(4);
  return GL_TRUE;""")
once(b"""        pbgl_mem_free(textures[i].data);
        textures[i].data = NULL;""",b"""        pbgl_mem_free(textures[i].data);
        textures[i].data = NULL;
        ++census_free_events;""")
once(b"""    pbgl_mem_free(pbgl.shared_palette_mem);
    pbgl.shared_palette_mem = NULL;""",b"""    pbgl_mem_free(pbgl.shared_palette_mem);
    pbgl.shared_palette_mem = NULL;
    ++census_palette_free_events;""")
once(b"""  tex_count = 0;
  tex_cap = 0;
}

GLuint pbgl_tex_get_cap""",b"""  tex_count = 0;
  tex_cap = 0;
  census_texture_state(5);
}

GLuint pbgl_tex_get_cap""")
once(b"""      tex->mipmap = GL_FALSE;
      tex->allocated = GL_FALSE;
    }
  }

  if (!tex->allocated)""",b"""      tex->mipmap = GL_FALSE;
      tex->allocated = GL_FALSE;
      census_texture_state(3);
    }
  }

  if (!tex->allocated)""")
once(b"""      tex->allocated = GL_FALSE;
      pbgl_set_error(GL_INVALID_ENUM);
      return;""",b"""      tex->allocated = GL_FALSE;
      census_texture_state(3);
      pbgl_set_error(GL_INVALID_ENUM);
      return;""")
if sys.argv[2]=="-":sys.stdout.buffer.write(src)
else:
    with pathlib.Path(sys.argv[2]).open("xb") as out: out.write(src)
