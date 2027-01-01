// Ordinary CPU vertex/texture memory must not be interpreted as NV2A addresses.
// PBGL requires contiguous client arrays and doesn't convert BGR or RGB5 pixels.
#include "xbox_pbgl_compat.h"
#include "xbox_runtime_receipts.h"
#include "xbox_pbgl_display.h"
#include "xbox_gl1_resource_receipt.h"
#include "xbox_gl1_pixel_math.h"
#if defined(DUKEMP_XBOX_GL1_WC_COPY) && DUKEMP_XBOX_GL1_WC_COPY
#include "xbox_gl1_wc_copy.h"
#endif
#if defined(DUKEMP_XBOX_STAGE_APPEND_EPOCH) && DUKEMP_XBOX_STAGE_APPEND_EPOCH
#if !defined(DUKEMP_XBOX_STAGE_CAPACITY) || !defined(DUKEMP_XBOX_STAGE_PRESSURE)
#error "append epoch requires checked capacity and pressure lifecycle"
#endif
#include "xbox_gl1_stage_epoch.h"
#endif
#if defined(DUKEMP_XBOX_STAGE_UV_DEDUP)
#include "xbox_gl1_uv_stage.h"
#endif
#if defined(DUKEMP_XBOX_DXT_TEXTURES)
#include "xbox_pbgl_dxt.h"
#include "xbox_dxt_codec.h"
#endif
#if defined(DUKEMP_XBOX_DXT_OPACITY_MEASURE)
#if !defined(DUKEMP_XBOX_DXT_TEXTURES)
#error "opacity measurement requires actual DXT owner"
#endif
#include "xbox_dxt_opacity_math.h"
#endif
#if defined(DUKEMP_XBOX_COLOR_CARDINALITY)
#include "xbox_gl1_color_cardinality.h"
#endif
#include <windows.h>
#if defined(DUKEMP_XBOX_STAGE_PRESSURE)
#include <xboxkrnl/xboxkrnl.h>
#endif
#define GL_GLEXT_PROTOTYPES
#include <GL/glext.h>
#include <pbgl.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#if defined(DUKEMP_XBOX_GL1_DRAW_MEASURE) && DUKEMP_XBOX_GL1_DRAW_MEASURE
#include "xbox_gl1_draw_measure.inc"
#endif
#if defined(DUKEMP_XBOX_GL1_FENCE_MEASURE) && DUKEMP_XBOX_GL1_FENCE_MEASURE
#include "xbox_gl1_fence_measure.inc"
#endif
#if defined(DUKEMP_XBOX_STAGE_SHARED_SLAB)
extern "C" void *duke_pbgl_stage_borrow(uint32_t);
extern "C" int duke_pbgl_stage_borrow_info(const void *,uint32_t[3]);
extern "C" int duke_pbgl_stage_borrow_release(const void *);
#endif
#if defined(DUKEMP_XBOX_GL1_INDEX_RANGE)
#include "xbox_gl1_index_span.h"
extern "C" void duke_pbgl_draw_elements16_range(GLenum,GLsizei,const void*,GLuint,GLuint);
#endif

// Read-only metadata for actual texture/contiguous staging ownership. No
// game pixel bytes, generated draw, timing or input enter this receipt.
static_assert(sizeof(resource_receipt_t)==120,"resource receipt layout");
extern "C" {
alignas(16) volatile resource_receipt_t duke_xbox_resource_receipt={
    {0x454b5544,0x43525352,0x314c4758,0x54504352},1,sizeof(resource_receipt_t),
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
};
}

#if defined(DUKEMP_XBOX_STAGE_PRESSURE)
// Source pressure retirement of the disposable staging owner after the
// existing GPU fence. This is not a texture allocation success receipt.
struct stage_trim_receipt_t {
    uint32_t magic[4],version,size,sequence,status,attempts,retired,
             texture_id,minimum_pages,stage_bytes,stage_physical,free_before,free_after;
};
static_assert(sizeof(stage_trim_receipt_t)==64,"stage trim receipt ABI");
extern "C" {
alignas(16) volatile stage_trim_receipt_t duke_xbox_stage_trim_receipt={
    {0x454b5544,0x4d495254,0x314c4758,0x54504352},1,sizeof(stage_trim_receipt_t),0,0,0,0,0,0,0,0,0,0
};
}
#endif
#if defined(DUKEMP_XBOX_COLOR_CARDINALITY)
// Optional numeric observation of fresh, non-mipped full source uploads.
// No source pixels, palette, addresses, hashes or texture data are emitted.
struct color_cardinality_receipt_t {
    uint32_t magic[4],version,size,sequence,status,attempts,id,width,height,
        source_format,internal_format,unique,scanned,pixels,indexed_min_pages,eligible,overflow;
};
static_assert(sizeof(color_cardinality_receipt_t)==80,"color cardinality ABI");
extern "C" {
alignas(16) volatile color_cardinality_receipt_t duke_xbox_color_cardinality_receipt={
    {0x454b5544,0x44524143,0x314c4758,0x54504352},1,sizeof(color_cardinality_receipt_t),0,0,0,0,0,0,0,0,0,0,0,0,0,0
};
}
#endif
namespace {
uint32_t receipt_sequence,attempts,completed,staging_peak,staging_allocations;
void start_receipt() {
    __atomic_store_n(&duke_xbox_resource_receipt.sequence,++receipt_sequence,__ATOMIC_SEQ_CST);
}
void end_receipt() {
    __atomic_store_n(&duke_xbox_resource_receipt.sequence,++receipt_sequence,__ATOMIC_RELEASE);
}
void begin_texture(unsigned kind,GLuint id,GLint level,GLsizei w,GLsizei h,
                   GLenum fmt,GLint internal,bool mips) {
    start_receipt();
    duke_xbox_resource_receipt.status=1;
    duke_xbox_resource_receipt.kind=kind;
    duke_xbox_resource_receipt.attempts=++attempts;
    duke_xbox_resource_receipt.completed=completed;
    duke_xbox_resource_receipt.id=id;
    duke_xbox_resource_receipt.level=(uint32_t)level;
    duke_xbox_resource_receipt.width=(uint32_t)w;
    duke_xbox_resource_receipt.height=(uint32_t)h;
    duke_xbox_resource_receipt.source_format=fmt;
    duke_xbox_resource_receipt.internal_format=(uint32_t)internal;
    duke_xbox_resource_receipt.native_type=0;
    duke_xbox_resource_receipt.input_bytes=0;
    duke_xbox_resource_receipt.scratch_bytes=0;
    duke_xbox_resource_receipt.scratch_virtual=0;
    duke_xbox_resource_receipt.free_before=port_xbox_gl1_free_pages();
    duke_xbox_resource_receipt.free_converted=0;
    duke_xbox_resource_receipt.free_uploaded=0;
    duke_xbox_resource_receipt.free_released=0;
    duke_xbox_resource_receipt.gl_error=0;
    duke_xbox_resource_receipt.expected_mips=mips;
    end_receipt();
}
void describe_conversion(unsigned input_bytes,unsigned scratch_bytes,bool committed,GLenum native_type) {
    start_receipt();
    duke_xbox_resource_receipt.status=2;
    duke_xbox_resource_receipt.input_bytes=input_bytes;
    duke_xbox_resource_receipt.scratch_bytes=scratch_bytes;
    duke_xbox_resource_receipt.scratch_virtual=committed;
    duke_xbox_resource_receipt.native_type=native_type;
    duke_xbox_resource_receipt.free_converted=port_xbox_gl1_free_pages();
    end_receipt();
}
void end_texture(GLenum error,uint32_t uploaded,bool released) {
    start_receipt();
    duke_xbox_resource_receipt.status=error==GL_NO_ERROR&&released?3:4;
    duke_xbox_resource_receipt.gl_error=error;
    duke_xbox_resource_receipt.free_uploaded=uploaded;
    duke_xbox_resource_receipt.free_released=port_xbox_gl1_free_pages();
    if (error==GL_NO_ERROR&&released) duke_xbox_resource_receipt.completed=++completed;
    end_receipt();
}
void stage_receipt(size_t size,bool allocated) {
    if (allocated) ++staging_allocations;
    if (size>staging_peak) staging_peak=(uint32_t)size;
    start_receipt();
    duke_xbox_resource_receipt.staging_live=(uint32_t)size;
    duke_xbox_resource_receipt.staging_peak=staging_peak;
    duke_xbox_resource_receipt.staging_allocations=staging_allocations;
    end_receipt();
}
struct array_t { const unsigned char *p; unsigned stride, bytes; bool enabled; };
array_t arrays[7]; // vertex, normal, color, four texture coordinates
unsigned client_unit, server_unit;
unsigned char *arena;
size_t arena_size;
#if defined(DUKEMP_XBOX_STAGE_APPEND_EPOCH) && DUKEMP_XBOX_STAGE_APPEND_EPOCH
size_t arena_epoch_cursor;
#endif
#if defined(DUKEMP_XBOX_STAGE_SHARED_SLAB)
bool arena_borrowed;
[[noreturn]] void hold(const char *why);
#endif
#if defined(DUKEMP_XBOX_STAGE_CAPACITY)
size_t arena_capacity;
struct stage_growth_receipt_t {
    uint32_t magic[4],version,size,sequence,status,first,count,bytes,old_logical,
             old_capacity,free_before,free_released,free_after,current_capacity,allocations;
};
static_assert(sizeof(stage_growth_receipt_t)==72,"stage growth receipt ABI");
extern "C" {
alignas(16) volatile stage_growth_receipt_t duke_xbox_stage_growth_receipt={
    {0x454b5544,0x574f5247,0x314c4758,0x54504352},1,sizeof(stage_growth_receipt_t)
};
}
uint32_t stage_growth_sequence;
void publish_stage_growth(stage_growth_receipt_t &r) {
    __atomic_store_n(&duke_xbox_stage_growth_receipt.sequence,++stage_growth_sequence,__ATOMIC_SEQ_CST);
    const unsigned char *src=(const unsigned char*)&r+7u*sizeof(uint32_t);
    volatile unsigned char *dst=(volatile unsigned char*)&duke_xbox_stage_growth_receipt+7u*sizeof(uint32_t);
    for(size_t i=0;i<sizeof(r)-7u*sizeof(uint32_t);++i)dst[i]=src[i];
    __atomic_store_n(&duke_xbox_stage_growth_receipt.sequence,++stage_growth_sequence,__ATOMIC_RELEASE);
}
#endif
void drop_stage_after_finish() {
#if defined(DUKEMP_XBOX_STAGE_SHARED_SLAB)
    if(arena_borrowed){
        if(!arena||!duke_pbgl_stage_borrow_release(arena))hold("invalid borrowed vertex release");
        arena_borrowed=false;
    }else
#endif
    if (arena) pbgl_free(arena);
    arena = nullptr;
    arena_size=0;
#if defined(DUKEMP_XBOX_STAGE_APPEND_EPOCH) && DUKEMP_XBOX_STAGE_APPEND_EPOCH
    arena_epoch_cursor=0;
#endif
#if defined(DUKEMP_XBOX_STAGE_CAPACITY)
    arena_capacity=0;
#endif
    stage_receipt(0,false);
}
#if defined(DUKEMP_XBOX_STAGE_PRESSURE)
uint32_t stage_owned_bytes() {
#if defined(DUKEMP_XBOX_STAGE_SHARED_SLAB)
    if(arena_borrowed){
        uint32_t info[3]={};
        return duke_pbgl_stage_borrow_info(arena,info)&&info[0]>=arena_size?info[2]:0u;
    }
#endif
    if(!arena||!arena_size||((uintptr_t)arena&4095u))return 0;
    SIZE_T actual=MmQueryAllocationSize(arena);
    if(actual<arena_size||actual>64u*1024u*1024u||(actual&4095u))return 0;
    return (uint32_t)actual;
}
uint32_t stage_trim_sequence,stage_trim_attempts,stage_trim_retired;
void stage_trim_publish(uint32_t status,GLuint id,uint32_t need,uint32_t bytes,
                        uint32_t physical,uint32_t before,uint32_t after) {
    __atomic_store_n(&duke_xbox_stage_trim_receipt.sequence,++stage_trim_sequence,__ATOMIC_SEQ_CST);
    duke_xbox_stage_trim_receipt.status=status;
    duke_xbox_stage_trim_receipt.attempts=stage_trim_attempts;
    duke_xbox_stage_trim_receipt.retired=stage_trim_retired;
    duke_xbox_stage_trim_receipt.texture_id=id;
    duke_xbox_stage_trim_receipt.minimum_pages=need;
    duke_xbox_stage_trim_receipt.stage_bytes=bytes;
    duke_xbox_stage_trim_receipt.stage_physical=physical;
    duke_xbox_stage_trim_receipt.free_before=before;
    duke_xbox_stage_trim_receipt.free_after=after;
    __atomic_store_n(&duke_xbox_stage_trim_receipt.sequence,++stage_trim_sequence,__ATOMIC_RELEASE);
}
#endif
GLuint bound[4];
struct texture_t { GLuint name; GLint internal; GLsizei base_width,base_height; bool expected_mips;
#if defined(DUKEMP_XBOX_DXT_TEXTURES)
    bool dxt_eligible; uint8_t dxt_levels,dxt_mode;
#if defined(DUKEMP_XBOX_DXT_OPACITY_MEASURE)
    port_dxt_opacity_t opacity;
#endif
#endif
    texture_t *next; };
texture_t *textures;
#if defined(DUKEMP_XBOX_GL1_TEXTURE_META) && DUKEMP_XBOX_GL1_TEXTURE_META
#include "xbox_gl1_texture_meta_lookup.inc"
#endif
[[noreturn]] void hold(const char *why) {
    printf("DukeMP Xbox GL1 hold: %s\n", why);
    abort();
    __builtin_unreachable();
}
void checked(const char *why) {
    if (glGetError() != GL_NO_ERROR) hold(why);
}
unsigned array_index(GLenum type) {
    switch (type) {
    case GL_VERTEX_ARRAY: return 0;
    case GL_NORMAL_ARRAY: return 1;
    case GL_COLOR_ARRAY: return 2;
    case GL_TEXTURE_COORD_ARRAY: return 3 + client_unit;
    default: hold("unsupported source client array");
    }
}
void set(unsigned i, unsigned bytes, GLsizei stride, const void *p) {
    if (stride < 0 || (stride && (unsigned)stride < bytes) || stride > 65536)
        hold("unsupported client stride");
    arrays[i].p = (const unsigned char *)p;
    arrays[i].stride = stride ? (unsigned)stride : bytes;
    arrays[i].bytes = bytes;
}
void stage(unsigned first, unsigned count) {
    if (!count || count > 65536 || first > 65536 - count || !arrays[0].enabled)
        hold("source draw vertex extent");
#if defined(DUKEMP_XBOX_STAGE_UV_DEDUP)
    duke_gl1_uv_plan_t uv_plan;
    if(!duke_gl1_uv_stage_plan(arrays,first,count,uv_plan))hold("invalid source client extent");
    const size_t *offsets=uv_plan.offsets;
    const size_t bytes=uv_plan.bytes;
#else
    size_t offsets[7], bytes = 0;
    for (unsigned i = 0; i < 7; ++i) {
        offsets[i] = bytes;
        if (!arrays[i].enabled) continue;
        const array_t &a = arrays[i];
        if (!a.p || !a.bytes || !a.stride ||
            (size_t)(first + count - 1) > (SIZE_MAX - a.bytes) / a.stride ||
            (uintptr_t)a.p > UINTPTR_MAX - ((size_t)(first + count - 1) * a.stride + a.bytes))
            hold("invalid source client extent");
        bytes += ((size_t)count * a.bytes + 15) & ~(size_t)15;
    }
#endif
    // The engine reuses CPU arrays after each draw; don't overwrite storage
    // while its prior draw is still owned by the GPU.
#if defined(DUKEMP_XBOX_STAGE_APPEND_EPOCH) && DUKEMP_XBOX_STAGE_APPEND_EPOCH
    duke_gl1_epoch_plan_t epoch={};
    if((arena!=nullptr)!=(arena_capacity!=0)||
       (arena&&(((uintptr_t)arena&15u)||(uintptr_t)arena>UINTPTR_MAX-arena_capacity))||
       !duke_gl1_plan_epoch(arena_capacity,arena_size,arena_epoch_cursor,bytes,epoch))
        hold("invalid stage epoch owner");
    // Only 64-byte absolute-aligned backing qualifies for fresh subspans.
    // Every other genuine owner uses the original full completion path.
    if(arena&&((uintptr_t)arena&63u)&&epoch.action==duke_gl1_epoch_action::append)
        epoch={duke_gl1_epoch_action::fence,0,arena_capacity};
    if(epoch.action!=duke_gl1_epoch_action::append) {
        glFinish();
        checked("prior draw completion");
    }
#else
#if defined(DUKEMP_XBOX_GL1_DRAW_MEASURE) && DUKEMP_XBOX_GL1_DRAW_MEASURE
    gdm_shape(count,bytes);
#endif
    glFinish();
    checked("prior draw completion");
#if defined(DUKEMP_XBOX_GL1_DRAW_MEASURE) && DUKEMP_XBOX_GL1_DRAW_MEASURE
    gdm_point(2);
#endif
#endif
#if defined(DUKEMP_XBOX_STAGE_CAPACITY)
    if(bytes>arena_size) {
        stage_growth_receipt_t r={};
        r.status=1;r.first=first;r.count=count;r.bytes=(uint32_t)bytes;
        r.old_logical=(uint32_t)arena_size;r.old_capacity=(uint32_t)arena_capacity;
        r.free_before=r.free_released=r.free_after=port_xbox_gl1_free_pages();
        r.allocations=staging_allocations;
        if(arena && bytes<=arena_capacity) {
            // The complete previous GPU use was fenced above. The actual
            // kernel-owned contiguous extent already covers this request.
            arena_size=bytes;stage_receipt(arena_size,false);
            r.status=3;r.current_capacity=(uint32_t)arena_capacity;
            publish_stage_growth(r);
        } else {
            drop_stage_after_finish();r.free_released=port_xbox_gl1_free_pages();
            publish_stage_growth(r);
#if defined(DUKEMP_XBOX_STAGE_SHARED_SLAB)
            arena=(unsigned char*)duke_pbgl_stage_borrow((uint32_t)bytes);
            arena_borrowed=arena!=nullptr;
            if(!arena)
#endif
            arena=(unsigned char*)pbgl_alloc(bytes);
            r.free_after=port_xbox_gl1_free_pages();
            if(!arena){r.status=4;publish_stage_growth(r);hold("contiguous vertex allocation");}
            arena_size=bytes;
#if defined(DUKEMP_XBOX_STAGE_SHARED_SLAB)
            if(arena_borrowed){
                uint32_t info[3]={};
                if(!duke_pbgl_stage_borrow_info(arena,info)||info[1]!=4096u)hold("invalid borrowed vertex capacity");
                arena_capacity=info[0];
            }else
#endif
            arena_capacity=stage_owned_bytes();
            if(arena_capacity<bytes){r.status=5;publish_stage_growth(r);hold("invalid contiguous vertex capacity");}
#if defined(DUKEMP_XBOX_STAGE_SHARED_SLAB)
            stage_receipt(arena_size,!arena_borrowed);r.status=arena_borrowed?6u:2u;
#else
            stage_receipt(arena_size,true);r.status=2;
#endif
            r.current_capacity=(uint32_t)arena_capacity;
            r.allocations=staging_allocations;publish_stage_growth(r);
        }
    }
#else
    if (bytes > arena_size) {
        drop_stage_after_finish();
        arena = (unsigned char *)pbgl_alloc(bytes);
        if (!arena) hold("contiguous vertex allocation");
        arena_size = bytes;
        stage_receipt(arena_size,true);
    }
#endif
#if defined(DUKEMP_XBOX_STAGE_APPEND_EPOCH) && DUKEMP_XBOX_STAGE_APPEND_EPOCH
    size_t base=epoch.base,next=epoch.next;
    if(epoch.action==duke_gl1_epoch_action::grow) {
        base=0;
        if(!duke_gl1_epoch_after_fence(arena_capacity,bytes,next))
            hold("invalid grown stage epoch");
    }
    if(!arena||((uintptr_t)arena&15u)||(uintptr_t)arena>UINTPTR_MAX-arena_capacity||
       base>arena_capacity||bytes>arena_capacity-base||next>arena_capacity||
       next<base+bytes||(base&63u))hold("invalid stage epoch extent");
    if((uintptr_t)arena&63u) {
        if(base)hold("unaligned stage epoch");
        next=arena_capacity;
    }
    arena_epoch_cursor=next;
#endif
#if defined(DUKEMP_XBOX_GL1_DRAW_MEASURE) && DUKEMP_XBOX_GL1_DRAW_MEASURE
    gdm_point(3);
#endif
    for (unsigned i = 0; i < 7; ++i) {
        const array_t &a = arrays[i];
        if (!a.enabled) continue;
#if defined(DUKEMP_XBOX_STAGE_APPEND_EPOCH) && DUKEMP_XBOX_STAGE_APPEND_EPOCH
        unsigned char *dst = arena + base + offsets[i];
#else
        unsigned char *dst = arena + offsets[i];
#endif
#if defined(DUKEMP_XBOX_STAGE_UV_DEDUP)
        if(uv_plan.owner[i]==i) {
#endif
        const unsigned char *src = a.p + (size_t)first * a.stride;
        if (a.stride == a.bytes) {
#if defined(DUKEMP_XBOX_GL1_WC_COPY) && DUKEMP_XBOX_GL1_WC_COPY
            if(!port_xbox_wc_copy_packed(dst,src,(size_t)count*a.bytes))
#endif
                memcpy(dst, src, (size_t)count * a.bytes);
        }
        else for (unsigned j = 0; j < count; ++j)
            memcpy(dst + (size_t)j * a.bytes, src + (size_t)j * a.stride, a.bytes);
#if defined(DUKEMP_XBOX_STAGE_UV_DEDUP)
        }
#endif
        // Pinned PBGL forwards stride literally to NV2A; GL's zero
        // stride convention must become the real packed byte stride.
        switch (i) {
        case 0: glVertexPointer(3, GL_FLOAT, 12, dst); break;
        case 1: glNormalPointer(GL_FLOAT, 12, dst); break;
        case 2: glColorPointer(4, GL_UNSIGNED_BYTE, 4, dst); break;
        default:
            glClientActiveTexture(GL_TEXTURE0 + i - 3);
            glTexCoordPointer(2, GL_FLOAT, 8, dst);
            break;
        }
    }
    glClientActiveTexture(GL_TEXTURE0 + client_unit);
    checked("binding actual staged client arrays");
}
texture_t *find(GLuint id) {
#if defined(DUKEMP_XBOX_GL1_TEXTURE_META) && DUKEMP_XBOX_GL1_TEXTURE_META
    return meta_find(id);
#else
    for (texture_t *t = textures; t; t = t->next)
        if (t->name == id) return t;
    return nullptr;
#endif
}
texture_t *record(GLuint id) {
    if (!id) hold("source texture name zero");
    texture_t *t = find(id);
    if (!t) {
        t = (texture_t *)malloc(sizeof(*t));
        if (!t) hold("texture metadata allocation");
#if defined(DUKEMP_XBOX_DXT_TEXTURES)
        *t = {id,0,0,0,false,false,0,0,
#if defined(DUKEMP_XBOX_DXT_OPACITY_MEASURE)
            {},
#endif
            textures};
#else
        *t = {id, 0, 0, 0, false, textures};
#endif
        textures = t;
#if defined(DUKEMP_XBOX_GL1_TEXTURE_META) && DUKEMP_XBOX_GL1_TEXTURE_META
        meta_new(id,t);
#endif
    }
    return t;
}
void forget(GLuint id) {
    texture_t **t = &textures;
    while (*t && (*t)->name != id) t = &(*t)->next;
    if (*t) { texture_t *old = *t;
#if defined(DUKEMP_XBOX_GL1_TEXTURE_META) && DUKEMP_XBOX_GL1_TEXTURE_META
        meta_forget(id,old);
#endif
        *t = old->next; free(old); }
}
bool power2(GLsizei x) { return x > 0 && x <= 4096 && !(x & (x - 1)); }
struct pixels_t {
    const void *ptr; void *owned; GLenum type;
    size_t source_bytes,scratch_bytes;
    bool committed;
};
struct pixel_plan_t {
    bool bgr,deep,rgba4,rgb5;
    unsigned components,bytespp;
    GLenum native_type;
    size_t n,source_bytes,scratch_bytes;
};
pixel_plan_t plan_pixels(GLint internal,GLsizei w,GLsizei h,GLenum fmt,GLenum type,const void *data) {
    if (type != GL_UNSIGNED_BYTE || !data || w <= 0 || h <= 0 || w > 4096 || h > 4096)
        hold("unsupported source texture extent/type");
    bool bgr=fmt==GL_BGR||fmt==GL_BGRA;
    unsigned components=(fmt==GL_RGB||fmt==GL_BGR)?3:(fmt==GL_RGBA||fmt==GL_BGRA)?4:0;
    if(!components)hold("unsupported source pixel format");
    bool deep=internal==GL_RGB8||internal==GL_RGBA8;
    bool rgba4=internal==GL_RGBA4,rgb5=internal==GL_RGB5;
    if(!deep&&!rgba4&&!rgb5&&internal!=GL_RGB5_A1)hold("unsupported source internal texture format");
    size_t n=(size_t)w*h,source_bytes=n*components;
    unsigned bytespp=deep?4u:2u;
    GLenum native_type=deep?GL_UNSIGNED_BYTE:rgba4?GL_UNSIGNED_SHORT_4_4_4_4:GL_UNSIGNED_SHORT_5_5_5_1;
    bool direct=internal==GL_RGBA8&&fmt==GL_RGBA;
    if(internal==GL_RGB8&&fmt==GL_RGBA) {
        const unsigned char *p=(const unsigned char *)data;
        direct=true;
        for(size_t i=0;i<n;++i)if(p[i*4+3]!=255){direct=false;break;}
    }
    return {bgr,deep,rgba4,rgb5,components,bytespp,native_type,n,source_bytes,direct?0:n*bytespp};
}
#if defined(DUKEMP_XBOX_COLOR_CARDINALITY)
uint32_t color_cardinality_sequence,color_eligible,color_overflow;
void observe_color_cardinality(const texture_t&t,GLint level,GLint internal,GLsizei w,GLsizei h,GLenum fmt,const pixel_plan_t&p,const void*data){
    if(level||t.internal||t.expected_mips||!p.deep||w>512||h>512||!p.n)return;
    port_xbox_gl1_cardinality c={};
    if(!port_xbox_gl1_count_colors({p.components,p.bgr,p.deep,p.rgba4,p.rgb5,internal==GL_RGB8},(const unsigned char*)data,(unsigned)p.n,c))return;
    if(c.unique>256u)++color_overflow;else ++color_eligible;
    auto&r=duke_xbox_color_cardinality_receipt;
    __atomic_store_n(&r.sequence,++color_cardinality_sequence,__ATOMIC_SEQ_CST);
    r.status=c.unique>256u?2u:1u;r.attempts=attempts;r.id=t.name;r.width=(uint32_t)w;r.height=(uint32_t)h;
    r.source_format=fmt;r.internal_format=(uint32_t)internal;r.unique=c.unique;r.scanned=c.scanned;r.pixels=(uint32_t)p.n;
    r.indexed_min_pages=port_xbox_gl1_indexed_min_pages((unsigned)p.n,c.unique);r.eligible=color_eligible;r.overflow=color_overflow;
    __atomic_store_n(&r.sequence,++color_cardinality_sequence,__ATOMIC_RELEASE);
}
#endif
#if defined(DUKEMP_XBOX_DXT_TEXTURES)
struct dxt_receipt_t {uint32_t magic[4],version,size,sequence,status,id,level,width,height,logical,mode,mips,bytes,total,blocks,allocations,uploads,updates,free_before,free_after,error;};
static_assert(sizeof(dxt_receipt_t)==96,"DXT receipt ABI");
extern "C" {alignas(16) volatile dxt_receipt_t duke_xbox_dxt_receipt={{0x454b5544,0x54584452,0x314c4758,0x54504352},1,sizeof(dxt_receipt_t)};}
uint32_t dxt_sequence,dxt_allocations,dxt_uploads,dxt_updates;
struct dxt_context {port_xbox_dxt_input input;const unsigned char*data;unsigned w,h,tw,th,x,y;port_xbox_dxt_mode mode;unsigned blocks;bool update;};
int dxt_encode(void*opaque,unsigned bx,unsigned by,const unsigned char*old,unsigned bytes,unsigned char*out){
    auto&c=*(dxt_context*)opaque;if(bytes!=port_xbox_dxt_block_bytes(c.mode))return 0;
    bool ok=c.update?port_xbox_dxt_patch_block(c.input,c.data,c.tw,c.th,c.x,c.y,c.w,c.h,bx,by,c.mode,old,out):port_xbox_dxt_encode_block(c.input,c.data,c.w,c.h,bx,by,c.mode,out);
    if(ok)++c.blocks;return ok?1:0;
}
void dxt_publish(const texture_t&t,GLint level,GLint internal,GLsizei w,GLsizei h,unsigned mode,unsigned blocks,unsigned before,unsigned error){
    unsigned q[6]={};(void)duke_pbgl_dxt_info((unsigned)level,q);auto&r=duke_xbox_dxt_receipt;
    __atomic_store_n(&r.sequence,++dxt_sequence,__ATOMIC_SEQ_CST);
    r.status=error?2u:1u;r.id=t.name;r.level=(uint32_t)level;r.width=(uint32_t)w;r.height=(uint32_t)h;r.logical=(uint32_t)internal;r.mode=mode;r.mips=q[4];r.bytes=q[3];r.total=q[5];r.blocks=blocks;r.allocations=dxt_allocations;r.uploads=dxt_uploads;r.updates=dxt_updates;r.free_before=before;r.free_after=port_xbox_gl1_free_pages();r.error=error;
    __atomic_store_n(&r.sequence,++dxt_sequence,__ATOMIC_RELEASE);
}
#if defined(DUKEMP_XBOX_DXT_OPACITY_MEASURE)
#include "xbox_dxt_opacity_observer.inc"
#endif
#endif
void convert_into(const pixel_plan_t &p,GLint internal,unsigned char *out,const unsigned char *data,size_t n) {
    port_xbox_gl1_convert_pixels({p.components,p.bgr,p.deep,p.rgba4,p.rgb5,internal==GL_RGB8},out,data,n);
}
#if defined(DUKEMP_XBOX_STAGE_PRESSURE)
void trim_stage_for_new_storage(const texture_t &t,GLint level,uint32_t storage_bytes) {
    // Fresh source-owned storage only. The caller already completed the
    // original glFinish fence; bytes is the allocation's checked minimum.
    if(level||t.internal||!arena||!arena_size||!storage_bytes)return;
    uint32_t need=storage_bytes/4096u+(storage_bytes%4096u!=0),before=0,after=0;
    if(!port_xbox_gl1_query_free_pages(before)||before>=need)return;
    ++stage_trim_attempts;
    uint32_t bytes=(uint32_t)arena_size,physical=stage_owned_bytes();
    if(!physical) {
        stage_trim_publish(3,t.name,need,bytes,0,before,0);
        return; // No unproved release. Original image path remains intact.
    }
    stage_trim_publish(1,t.name,need,bytes,physical,before,0);
    drop_stage_after_finish();
    ++stage_trim_retired;
    bool measured=port_xbox_gl1_query_free_pages(after);
    stage_trim_publish(measured?2u:4u,t.name,need,bytes,physical,before,after);
}
void trim_stage_for_new_image(const texture_t &t,GLint level,const pixel_plan_t &p) {
    // Preserve the original direct-path base storage threshold exactly.
    if(!p.n||!p.bytespp||p.n>UINT32_MAX/p.bytespp)return;
    trim_stage_for_new_storage(t,level,(uint32_t)(p.n*p.bytespp));
}
#endif
constexpr unsigned chunk_capacity=4096;
alignas(16) unsigned char chunk_scratch[chunk_capacity];
#if defined(DUKEMP_XBOX_SMALL_CONVERSION)
struct small_convert_receipt_t {
    uint32_t magic[4],version,size,sequence,uses,last_bytes,max_bytes,source_bytes,free_before,free_after;
};
static_assert(sizeof(small_convert_receipt_t)==52,"small conversion receipt ABI");
extern "C" {
alignas(16) volatile small_convert_receipt_t duke_xbox_small_convert_receipt={
    {0x454b5544,0x564e4f43,0x314c4758,0x54504352},1,sizeof(small_convert_receipt_t),0,0,0,0,0,0,0
};
}
uint32_t small_convert_sequence,small_convert_count,small_convert_peak;
void note_small_convert(const pixel_plan_t &p,uint32_t before) {
    __atomic_store_n(&duke_xbox_small_convert_receipt.sequence,++small_convert_sequence,__ATOMIC_SEQ_CST);
    duke_xbox_small_convert_receipt.uses=++small_convert_count;
    duke_xbox_small_convert_receipt.last_bytes=(uint32_t)p.scratch_bytes;
    if(p.scratch_bytes>small_convert_peak)small_convert_peak=(uint32_t)p.scratch_bytes;
    duke_xbox_small_convert_receipt.max_bytes=small_convert_peak;
    duke_xbox_small_convert_receipt.source_bytes=(uint32_t)p.source_bytes;
    duke_xbox_small_convert_receipt.free_before=before;
    duke_xbox_small_convert_receipt.free_after=port_xbox_gl1_free_pages();
    __atomic_store_n(&duke_xbox_small_convert_receipt.sequence,++small_convert_sequence,__ATOMIC_RELEASE);
}
#endif
#if defined(DUKEMP_XBOX_HEAP_PRESSURE_TRIM)
extern "C" size_t dlmalloc_footprint(void);
extern "C" int dlmalloc_trim(size_t);
struct heap_trim_receipt_t {
    uint32_t magic[4],version,size,sequence,attempts,last_id,minimum_pages,
             footprint_before,footprint_after,free_before,free_after,result;
};
static_assert(sizeof(heap_trim_receipt_t)==60,"heap trim receipt ABI");
extern "C" {
alignas(16) volatile heap_trim_receipt_t duke_xbox_heap_trim_receipt={
    {0x454b5544,0x4d525448,0x314c4758,0x54504352},1,sizeof(heap_trim_receipt_t),0,0,0,0,0,0,0,0,0
};
}
uint32_t heap_trim_sequence,heap_trim_attempts;
void trim_heap_for_new_storage(const texture_t &t,GLint level,uint64_t bytes,bool dedicated) {
    // Only fresh level-zero storage with a genuine deficit, after the
    // original checked GPU fence and ordinary disposable stage retirement.
    if(level||t.internal||!bytes||bytes>64u*1024u*1024u)return;
    const uint32_t need=(uint32_t)((bytes+4095u)/4096u);
    uint32_t before=0,after=0;
    // Existing ordinary one-page requests can use already-backed slab slots.
    // Compressed owners are dedicated, so even a one-page deficit is real.
    if((!dedicated&&need<2u)||!port_xbox_gl1_query_free_pages(before)||before>=need)return;
    const size_t fp=dlmalloc_footprint();
    const int result=dlmalloc_trim(0); // public locked owner; no heap traversal by adapter.
    const size_t fp_after=dlmalloc_footprint();
    bool observed=port_xbox_gl1_query_free_pages(after);
    __atomic_store_n(&duke_xbox_heap_trim_receipt.sequence,++heap_trim_sequence,__ATOMIC_SEQ_CST);
    duke_xbox_heap_trim_receipt.attempts=++heap_trim_attempts;
    duke_xbox_heap_trim_receipt.last_id=t.name;
    duke_xbox_heap_trim_receipt.minimum_pages=need;
    duke_xbox_heap_trim_receipt.footprint_before=(uint32_t)fp;
    duke_xbox_heap_trim_receipt.footprint_after=(uint32_t)fp_after;
    duke_xbox_heap_trim_receipt.free_before=before;
    duke_xbox_heap_trim_receipt.free_after=observed?after:UINT32_MAX;
    duke_xbox_heap_trim_receipt.result=(uint32_t)result;
    __atomic_store_n(&duke_xbox_heap_trim_receipt.sequence,++heap_trim_sequence,__ATOMIC_RELEASE);
}
void trim_heap_for_new_image(const texture_t &t,GLint level,GLsizei w,GLsizei h,const pixel_plan_t &p) {
    if(level||t.internal||w<=0||h<=0||!p.bytespp)return;
    uint64_t bytes=(uint64_t)(unsigned)w*(unsigned)h*p.bytespp;
    if(t.expected_mips) {
        unsigned mw=(unsigned)w,mh=(unsigned)h;
        while(mw>1||mh>1){mw=mw>1?mw>>1:1;mh=mh>1?mh>>1:1;bytes+=(uint64_t)mw*mh*p.bytespp;}
    }
    trim_heap_for_new_storage(t,level,bytes,false);
}
#endif
pixels_t convert(const pixel_plan_t &p,GLint internal,const void *data) {
    if(!p.scratch_bytes)return {data,nullptr,p.native_type,p.source_bytes,0,false};
#if defined(DUKEMP_XBOX_SMALL_CONVERSION)
    // PBGL consumes the exact converted bytes synchronously during the
    // following glTexImage/SubImage call. This is the same bounded scratch
    // already owned by the serial chunk converter, never a heap owner.
    if(p.scratch_bytes<=chunk_capacity) {
        uint32_t before=port_xbox_gl1_free_pages();
        convert_into(p,internal,chunk_scratch,(const unsigned char*)data,p.n);
        note_small_convert(p,before);
        return {chunk_scratch,nullptr,p.native_type,p.source_bytes,p.scratch_bytes,false};
    }
#endif
    const size_t scratch_bytes=p.scratch_bytes,source_bytes=p.source_bytes;
    // Retain the existing whole-image fallback and its ownership/error path.
    const bool committed=scratch_bytes>=4096;
    unsigned char *out=(unsigned char *)(committed?
        VirtualAlloc(nullptr,scratch_bytes,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE):
        malloc(scratch_bytes));
    if(!out) {
        start_receipt();
        duke_xbox_resource_receipt.status=5;
        duke_xbox_resource_receipt.input_bytes=(unsigned)source_bytes;
        duke_xbox_resource_receipt.scratch_bytes=(unsigned)scratch_bytes;
        duke_xbox_resource_receipt.scratch_virtual=0;
        duke_xbox_resource_receipt.free_converted=port_xbox_gl1_free_pages();
        end_receipt();
        hold("texture conversion allocation");
    }
    convert_into(p,internal,out,(const unsigned char *)data,p.n);
    return {out,out,p.native_type,source_bytes,scratch_bytes,committed};
}
uint32_t chunk_seq,chunk_attempts,chunk_completed;
struct chunk_receipt_t {
    uint32_t magic[4],version,size,sequence,status,attempts,completed,kind,id,level,
      width,height,input_bytes,whole_scratch,capacity,max_used,chunks,done,error,
      free_before,free_after_storage,free_after_upload;
};
static_assert(sizeof(chunk_receipt_t)==100,"chunk receipt");
extern "C" {
alignas(16) volatile chunk_receipt_t duke_xbox_gl1_chunk_receipt={
    {0x454b5544,0x4b4e4843,0x314c4758,0x54504352},1,sizeof(chunk_receipt_t),
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
};
}
void publish_chunk(const chunk_receipt_t &r) {
    __atomic_store_n(&duke_xbox_gl1_chunk_receipt.sequence,++chunk_seq,__ATOMIC_SEQ_CST);
    const unsigned char *src=(const unsigned char *)&r+7*sizeof(uint32_t);
    volatile unsigned char *dst=(volatile unsigned char *)&duke_xbox_gl1_chunk_receipt+7*sizeof(uint32_t);
    for(size_t i=0;i<sizeof(r)-7*sizeof(uint32_t);++i)dst[i]=src[i];
    __atomic_store_n(&duke_xbox_gl1_chunk_receipt.sequence,++chunk_seq,__ATOMIC_RELEASE);
}
bool mip_extent(const texture_t &t,GLint level,GLsizei &w,GLsizei &h) {
    w=t.base_width;h=t.base_height;
    if(level<0||level>=12||!power2(w)||!power2(h))return false;
    while(level--) {
        if(w==1&&h==1)return false;
        if(w>1)w>>=1;
        if(h>1)h>>=1;
    }
    return true;
}
bool chunk_allowed(const pixel_plan_t &p) {
    if(p.scratch_bytes<=chunk_capacity)return false;
    // PBGL's subimage path deliberately does not auto-generate mips.
    // Retain original whole-image behavior for an actual nonzero setting.
    // Query errors are recorded and held, never silently cleared.
    GLint generate=1;
    glGetTexParameteriv(GL_TEXTURE_2D,GL_GENERATE_MIPMAP,&generate);
    GLenum e=glGetError();
    if(e!=GL_NO_ERROR) {
        end_texture(e,port_xbox_gl1_free_pages(),true);
        hold("native auto mip state");
    }
    return generate==0;
}
GLenum upload_chunks(const pixel_plan_t &p,GLenum target,GLint level,GLint internal,
                     GLint x,GLint y,GLsizei w,GLsizei h,const void *data,chunk_receipt_t &r) {
    const unsigned char *src=(const unsigned char *)data;
    // Exact original row-major spans, same shared converter as whole path.
    unsigned row=0,col=0;
    port_xbox_gl1_chunk_span span{};
    while(port_xbox_gl1_next_chunk((unsigned)w,(unsigned)h,p.bytespp,chunk_capacity,row,col,span)) {
        unsigned used=(unsigned)(span.count*p.bytespp);
        if(used>r.max_used)r.max_used=used;
        convert_into(p,internal,chunk_scratch,src+span.source_pixel*p.components,span.count);
        ++r.chunks;
        glTexSubImage2D(target,level,x+(GLint)span.x,y+(GLint)span.y,(GLsizei)span.w,(GLsizei)span.h,
                        GL_RGBA,p.native_type,chunk_scratch);
        GLenum error=glGetError();
        if(error!=GL_NO_ERROR)return error;
        ++r.done;
    }
    return row==(unsigned)h&&!col?GL_NO_ERROR:GL_INVALID_VALUE;
}
GLenum chunk_texture(const pixel_plan_t &p,unsigned kind,GLuint id,GLenum target,GLint level,
                     GLint internal,GLint x,GLint y,GLsizei w,GLsizei h,GLint border,const void *data) {
    chunk_receipt_t r={};
    r.status=1;r.attempts=++chunk_attempts;r.completed=chunk_completed;
    r.kind=kind;r.id=id;r.level=(uint32_t)level;r.width=(uint32_t)w;r.height=(uint32_t)h;
    r.input_bytes=(uint32_t)p.source_bytes;r.whole_scratch=(uint32_t)p.scratch_bytes;
    r.capacity=chunk_capacity;r.free_before=port_xbox_gl1_free_pages();publish_chunk(r);
    // status 6: bounded shared conversion in flight, not full conversion success.
    start_receipt();
    duke_xbox_resource_receipt.status=6;
    duke_xbox_resource_receipt.input_bytes=(unsigned)p.source_bytes;
    duke_xbox_resource_receipt.scratch_bytes=chunk_capacity;
    duke_xbox_resource_receipt.scratch_virtual=0;
    duke_xbox_resource_receipt.native_type=p.native_type;
    duke_xbox_resource_receipt.free_converted=r.free_before;
    end_receipt();
    GLenum error=GL_NO_ERROR;
    if(kind==1) {
        glTexImage2D(target,level,internal,w,h,border,GL_RGBA,p.native_type,nullptr);
        error=glGetError();
    }
    r.free_after_storage=port_xbox_gl1_free_pages();r.status=2;publish_chunk(r);
    if(error==GL_NO_ERROR)error=upload_chunks(p,target,level,internal,x,y,w,h,data,r);
    r.error=error;r.free_after_upload=port_xbox_gl1_free_pages();
    r.status=error==GL_NO_ERROR?3:4;
    if(error==GL_NO_ERROR)r.completed=++chunk_completed;
    publish_chunk(r);
    end_texture(error,r.free_after_upload,true);
    return error;
}
bool release(pixels_t &pixels) {
    if (!pixels.owned) return true;
    bool released=true;
    if (pixels.committed) released=VirtualFree(pixels.owned,0,MEM_RELEASE)!=0;
    else free(pixels.owned);
    pixels.owned=nullptr;
    return released;
}
}
void port_xbox_gl1_reset_clients() {
    memset(arrays, 0, sizeof(arrays));
    memset(bound, 0, sizeof(bound));
    client_unit = server_unit = 0;
}
void port_xbox_gl1_release_clients() {
    glFinish();
    drop_stage_after_finish();
    while (textures) forget(textures->name);
#if defined(DUKEMP_XBOX_GL1_TEXTURE_META) && DUKEMP_XBOX_GL1_TEXTURE_META
    meta_close();
#endif
#if defined(DUKEMP_XBOX_DXT_OPACITY_MEASURE)
    opacity_invalidate();
#endif
    port_xbox_gl1_reset_clients();
}
void port_xbox_gl1_vertex(GLint n, GLenum t, GLsizei s, const GLvoid *p) {
    if (n != 3 || t != GL_FLOAT) hold("vertex format"); set(0,12,s,p);
}
void port_xbox_gl1_normal(GLenum t, GLsizei s, const GLvoid *p) {
    if (t != GL_FLOAT) hold("normal format"); set(1,12,s,p);
}
void port_xbox_gl1_color(GLint n, GLenum t, GLsizei s, const GLvoid *p) {
    if (n != 4 || t != GL_UNSIGNED_BYTE) hold("color format"); set(2,4,s,p);
}
void port_xbox_gl1_texcoord(GLint n, GLenum t, GLsizei s, const GLvoid *p) {
    if (n != 2 || t != GL_FLOAT) hold("texcoord format"); set(3+client_unit,8,s,p);
}
void port_xbox_gl1_client_active(GLenum u) {
    if (u < GL_TEXTURE0 || u >= GL_TEXTURE0 + 4) hold("client texture unit");
    glClientActiveTexture(u); checked("client texture unit"); client_unit = u - GL_TEXTURE0;
}
void port_xbox_gl1_enable_client(GLenum a) {
    glEnableClientState(a); checked("enable client array"); arrays[array_index(a)].enabled = true;
}
void port_xbox_gl1_disable_client(GLenum a) {
    glDisableClientState(a); checked("disable client array"); arrays[array_index(a)].enabled = false;
}
void port_xbox_gl1_arrays(GLenum m, GLint first, GLsizei n) {
    if (!n) return; // standard zero-count draw
    if (first < 0 || n < 0) hold("array range");
#if defined(DUKEMP_XBOX_GL1_DRAW_MEASURE) && DUKEMP_XBOX_GL1_DRAW_MEASURE
    gdm_begin(0,(unsigned)n);
#endif
    stage((unsigned)first, (unsigned)n);
#if defined(DUKEMP_XBOX_GL1_DRAW_MEASURE) && DUKEMP_XBOX_GL1_DRAW_MEASURE
    gdm_point(4);
#endif
    glDrawArrays(m,0,n); checked("array draw");
#if defined(DUKEMP_XBOX_GL1_DRAW_MEASURE) && DUKEMP_XBOX_GL1_DRAW_MEASURE
    gdm_point(5);
#endif
    port_xbox_gl1_note_draw((unsigned)n,false);
#if defined(DUKEMP_XBOX_GL1_DRAW_MEASURE) && DUKEMP_XBOX_GL1_DRAW_MEASURE
    gdm_finish();
#endif
}
void port_xbox_gl1_elements(GLenum m, GLsizei n, GLenum t, const GLvoid *p) {
    if (!n) return;
    if (n < 0 || n > 262144 || t != GL_UNSIGNED_SHORT || !p) hold("indexed draw extent/type");
#if defined(DUKEMP_XBOX_GL1_DRAW_MEASURE) && DUKEMP_XBOX_GL1_DRAW_MEASURE
    gdm_begin(1,(unsigned)n);
#endif
#if defined(DUKEMP_XBOX_GL1_INDEX_RANGE)
    duke_gl1_index_span_t range={};
    if(!duke_gl1_index_span(p,(uint32_t)n,&range))hold("indexed draw source range");
    stage(range.first,range.count);
#if defined(DUKEMP_XBOX_GL1_DRAW_MEASURE) && DUKEMP_XBOX_GL1_DRAW_MEASURE
    gdm_point(4);
#endif
    if(range.first)duke_pbgl_draw_elements16_range(m,n,p,range.first,range.count);
    else glDrawElements(m,n,t,p);
    checked("indexed draw");
#if defined(DUKEMP_XBOX_GL1_DRAW_MEASURE) && DUKEMP_XBOX_GL1_DRAW_MEASURE
    gdm_point(5);
#endif
#else
    unsigned last = 0;
    const unsigned char *src = (const unsigned char *)p;
    for (GLsizei i=0; i<n; ++i) {
        unsigned index = src[i*2] | ((unsigned)src[i*2+1]<<8);
        if (index > last) last = index;
    }
    stage(0,last+1);
#if defined(DUKEMP_XBOX_GL1_DRAW_MEASURE) && DUKEMP_XBOX_GL1_DRAW_MEASURE
    gdm_point(4);
#endif
    // Pinned PBGL synchronously copies these indices into its push buffer.
    glDrawElements(m,n,t,p); checked("indexed draw");
#if defined(DUKEMP_XBOX_GL1_DRAW_MEASURE) && DUKEMP_XBOX_GL1_DRAW_MEASURE
    gdm_point(5);
#endif
#endif
    port_xbox_gl1_note_draw((unsigned)n,true);
#if defined(DUKEMP_XBOX_GL1_DRAW_MEASURE) && DUKEMP_XBOX_GL1_DRAW_MEASURE
    gdm_finish();
#endif
}
void port_xbox_gl1_active(GLenum u) {
    if (u < GL_TEXTURE0 || u >= GL_TEXTURE0 + 4) hold("texture unit");
    glActiveTexture(u); checked("texture unit"); server_unit = u - GL_TEXTURE0;
}
void port_xbox_gl1_bind(GLenum t, GLuint id) {
    if (t != GL_TEXTURE_2D) hold("texture target");
    glBindTexture(t,id); checked("texture bind"); bound[server_unit]=id;
}
// Pinned PBGL mips[12] can represent 2048..1, not the complete
// thirteen-level 4096..1 chain. Report the compatible original limit.
int port_xbox_gl1_complete_mip_limit() { return 2048; }
void port_xbox_gl1_expect_mips(bool expected) {
    texture_t *t=record(bound[server_unit]);
    glTexParameteri(GL_TEXTURE_2D,GL_EXPECT_MIPMAPS_PBGL,expected?1:0);
    GLint actual=-1;
    glGetTexParameteriv(GL_TEXTURE_2D,GL_EXPECT_MIPMAPS_PBGL,&actual);
    checked("native expected mip count");
    if (actual!=(expected?1:0)) hold("native mip hint mismatch");
    t->expected_mips=actual!=0;
}
#if defined(DUKEMP_XBOX_DXT_TEXTURES)
void port_xbox_gl1_dxt_policy(bool eligible,unsigned levels){
    texture_t*t=record(bound[server_unit]);
    if(t->internal||!levels||levels>12u||(t->expected_mips!=(levels>1u)))hold("invalid original DXT policy");
    t->dxt_eligible=eligible;t->dxt_levels=(uint8_t)levels;
}
#endif
void port_xbox_gl1_delete(GLsizei n, const GLuint *names) {
    if (n < 0 || (n && !names)) hold("delete texture extent");
    if (!n) return;
#if defined(DUKEMP_XBOX_GL1_FENCE_MEASURE) && DUKEMP_XBOX_GL1_FENCE_MEASURE
    const unsigned gft_kind=4u;
    const gl1_fence_tick gft_first=gft_begin(gft_kind);
#endif
    glFinish();
#if defined(DUKEMP_XBOX_GL1_FENCE_MEASURE) && DUKEMP_XBOX_GL1_FENCE_MEASURE
    const gl1_fence_tick gft_last=gft_now();
#endif
    checked("texture completion");
#if defined(DUKEMP_XBOX_GL1_FENCE_MEASURE) && DUKEMP_XBOX_GL1_FENCE_MEASURE
    gft_end(gft_kind,gft_first,gft_last);
#endif
    glDeleteTextures(n,names); checked("texture deletion");
#if defined(DUKEMP_XBOX_DXT_OPACITY_MEASURE)
    bool changed=false;
#endif
    for (GLsizei i=0; i<n; ++i) {
#if defined(DUKEMP_XBOX_DXT_OPACITY_MEASURE)
        const texture_t*t=find(names[i]);if(t&&t->dxt_mode)changed=true;
#endif
        forget(names[i]);
        for (unsigned u=0;u<4;++u) if (bound[u]==names[i]) bound[u]=0;
    }
#if defined(DUKEMP_XBOX_DXT_OPACITY_MEASURE)
    if(changed)opacity_event(false);
#endif
}
void port_xbox_gl1_image(GLenum target, GLint level, GLint internal, GLsizei w, GLsizei h,
                        GLint border, GLenum fmt, GLenum type, const GLvoid *data) {
    if (target != GL_TEXTURE_2D || level < 0 || level >= 12 || border ||
        !power2(w) || !power2(h)) hold("unsupported texture dimensions/mip");
    texture_t *t = record(bound[server_unit]);
    begin_texture(1,t->name,level,w,h,fmt,internal,t->expected_mips);
    if (level && t->internal != internal) hold("mipmap internal format");
    if ((t->expected_mips && (w>2048 || h>2048)) ||
        (level && (t->base_width>2048 || t->base_height>2048)))
        hold("complete mip chain exceeds pinned backend storage");
#if defined(DUKEMP_XBOX_GL1_FENCE_MEASURE) && DUKEMP_XBOX_GL1_FENCE_MEASURE
    const unsigned gft_kind=level?1u:0u;
    const gl1_fence_tick gft_first=gft_begin(gft_kind);
#endif
    glFinish();
#if defined(DUKEMP_XBOX_GL1_FENCE_MEASURE) && DUKEMP_XBOX_GL1_FENCE_MEASURE
    const gl1_fence_tick gft_last=gft_now();
#endif
    checked("prior texture use");
#if defined(DUKEMP_XBOX_GL1_FENCE_MEASURE) && DUKEMP_XBOX_GL1_FENCE_MEASURE
    gft_end(gft_kind,gft_first,gft_last);
#endif
    pixel_plan_t p=plan_pixels(internal,w,h,fmt,type,data);
#if defined(DUKEMP_XBOX_DXT_TEXTURES)
    // Original no-compression / dynamic-image policy is supplied by hw_load.
    // Only large deep RGB/RGBA surfaces are selected, original dimensions and
    // explicit source mip levels are retained. UI/small/nocompress remain direct.
    size_t dxt_storage_bytes=0;
    if(!level&&!t->internal&&t->dxt_eligible&&p.n>=2048u&&w<=2048&&h<=2048&&(internal==GL_RGB8||internal==GL_RGBA8)){
        auto mode=internal==GL_RGB8?PORT_XBOX_DXT1:PORT_XBOX_DXT5;size_t direct_bytes=0;
        if(port_xbox_dxt_chain_budget((unsigned)w,(unsigned)h,t->dxt_levels,mode,direct_bytes,dxt_storage_bytes))t->dxt_mode=(uint8_t)mode;
    }
    if(t->dxt_mode){
        if(!level&&!t->internal){
            if(!dxt_storage_bytes||dxt_storage_bytes>UINT32_MAX)hold("invalid DXT storage budget");
#if defined(DUKEMP_XBOX_STAGE_PRESSURE)
            trim_stage_for_new_storage(*t,level,(uint32_t)dxt_storage_bytes);
#endif
#if defined(DUKEMP_XBOX_HEAP_PRESSURE_TRIM)
            trim_heap_for_new_storage(*t,level,dxt_storage_bytes,true);
#endif
        }
        unsigned before=port_xbox_gl1_free_pages(),error=GL_NO_ERROR;auto mode=(port_xbox_dxt_mode)t->dxt_mode;
        if(!level&&!t->internal){error=duke_pbgl_dxt_begin(mode==PORT_XBOX_DXT1?DUKE_PBGL_DXT1:DUKE_PBGL_DXT5,(unsigned)w,(unsigned)h,t->dxt_levels);if(!error)++dxt_allocations;}
        describe_conversion((unsigned)p.source_bytes,16u,false,GL_UNSIGNED_BYTE);
        dxt_context ctx={{p.components,p.bgr,internal==GL_RGB8,false},(const unsigned char*)data,(unsigned)w,(unsigned)h,(unsigned)w,(unsigned)h,0,0,mode,0,false};
        if(!error)error=duke_pbgl_dxt_upload((unsigned)level,(unsigned)w,(unsigned)h,dxt_encode,&ctx);
        if(!error)++dxt_uploads;end_texture(error,port_xbox_gl1_free_pages(),true);dxt_publish(*t,level,internal,w,h,(unsigned)mode,ctx.blocks,before,error);
        if(error){
#if defined(DUKEMP_XBOX_DXT_OPACITY_MEASURE)
            t->opacity={};opacity_event(true);
#endif
            hold("DXT texture upload/release");
        }
        port_xbox_gl1_note_texture(false);t->internal=internal;if(!level){t->base_width=w;t->base_height=h;}
#if defined(DUKEMP_XBOX_DXT_OPACITY_MEASURE)
        if(mode==PORT_XBOX_DXT5){
            bool had_complete=(t->opacity.known&port_dxt_opacity_complete)!=0;
            opacity_note(*t,(unsigned)level,p,data,true);
            if(!level||(!had_complete&&(t->opacity.known&port_dxt_opacity_complete)))opacity_event(false);
        }else if(!level)opacity_event(false);
#endif
        return;
    }
#endif
#if defined(DUKEMP_XBOX_COLOR_CARDINALITY)
    observe_color_cardinality(*t,level,internal,w,h,fmt,p,data);
#endif
#if defined(DUKEMP_XBOX_STAGE_PRESSURE)
    trim_stage_for_new_image(*t,level,p);
#endif
#if defined(DUKEMP_XBOX_HEAP_PRESSURE_TRIM)
    trim_heap_for_new_image(*t,level,w,h,p);
#endif
    GLsizei mw=0,mh=0;
    bool exact=level==0||(mip_extent(*t,level,mw,mh)&&w==mw&&h==mh);
    if(exact&&chunk_allowed(p)) {
        if(chunk_texture(p,1,t->name,target,level,internal,0,0,w,h,border,data)!=GL_NO_ERROR)
            hold("texture upload/release");
    } else {
        pixels_t pixels=convert(p,internal,data);
        describe_conversion((unsigned)pixels.source_bytes,(unsigned)pixels.scratch_bytes,pixels.committed,pixels.type);
        glTexImage2D(target,level,internal,w,h,border,GL_RGBA,pixels.type,pixels.ptr);
        GLenum error=glGetError();
        uint32_t uploaded=port_xbox_gl1_free_pages();
        bool released=release(pixels);
        end_texture(error,uploaded,released);
        if (error!=GL_NO_ERROR || !released) hold("texture upload/release");
    }
    port_xbox_gl1_note_texture(false);
    t->internal=internal;
    if (!level) { t->base_width=w; t->base_height=h; }
}
void port_xbox_gl1_subimage(GLenum target, GLint level, GLint x, GLint y, GLsizei w,
                           GLsizei h, GLenum fmt, GLenum type, const GLvoid *data) {
    if (target != GL_TEXTURE_2D || level < 0 || x < 0 || y < 0 || w < 0 || h < 0 ||
        x > 4096 || y > 4096 || w > 4096-x || h > 4096-y) hold("subimage extent");
    if (!w || !h) return;
    texture_t *t=find(bound[server_unit]);
    if (!t || !t->internal) hold("unowned subimage texture");
    begin_texture(2,t->name,level,w,h,fmt,t->internal,t->expected_mips);
#if defined(DUKEMP_XBOX_GL1_FENCE_MEASURE) && DUKEMP_XBOX_GL1_FENCE_MEASURE
    const unsigned gft_kind=level?3u:2u;
    const gl1_fence_tick gft_first=gft_begin(gft_kind);
#endif
    glFinish();
#if defined(DUKEMP_XBOX_GL1_FENCE_MEASURE) && DUKEMP_XBOX_GL1_FENCE_MEASURE
    const gl1_fence_tick gft_last=gft_now();
#endif
    checked("prior subimage use");
#if defined(DUKEMP_XBOX_GL1_FENCE_MEASURE) && DUKEMP_XBOX_GL1_FENCE_MEASURE
    gft_end(gft_kind,gft_first,gft_last);
#endif
    pixel_plan_t p=plan_pixels(t->internal,w,h,fmt,type,data);
#if defined(DUKEMP_XBOX_DXT_TEXTURES)
    if(t->dxt_mode){
        unsigned before=port_xbox_gl1_free_pages(),q[6]={},error=GL_NO_ERROR;auto mode=(port_xbox_dxt_mode)t->dxt_mode;
        if(!duke_pbgl_dxt_info((unsigned)level,q))hold("unowned DXT update");
        describe_conversion((unsigned)p.source_bytes,16u,false,GL_UNSIGNED_BYTE);
        dxt_context ctx={{p.components,p.bgr,t->internal==GL_RGB8,false},(const unsigned char*)data,(unsigned)w,(unsigned)h,q[1],q[2],(unsigned)x,(unsigned)y,mode,0,true};
        error=duke_pbgl_dxt_update((unsigned)level,(unsigned)x,(unsigned)y,(unsigned)w,(unsigned)h,dxt_encode,&ctx);
        if(!error)++dxt_updates;end_texture(error,port_xbox_gl1_free_pages(),true);dxt_publish(*t,level,t->internal,w,h,(unsigned)mode,ctx.blocks,before,error);
        if(error){
#if defined(DUKEMP_XBOX_DXT_OPACITY_MEASURE)
            t->opacity={};opacity_event(true);
#endif
            hold("DXT subimage upload/release");
        }
        port_xbox_gl1_note_texture(true);
#if defined(DUKEMP_XBOX_DXT_OPACITY_MEASURE)
        if(mode==PORT_XBOX_DXT5){opacity_note(*t,(unsigned)level,p,data,!x&&!y&&(unsigned)w==q[1]&&(unsigned)h==q[2]);opacity_event(false);}
#endif
        return;
    }
#endif
    GLsizei mw=0,mh=0;
    bool exact=level==0&&mip_extent(*t,level,mw,mh)&&x<=mw&&y<=mh&&w<=mw-x&&h<=mh-y;
    if(exact&&chunk_allowed(p)) {
        if(chunk_texture(p,2,t->name,target,level,t->internal,x,y,w,h,0,data)!=GL_NO_ERROR)
            hold("subimage upload/release");
    } else {
        pixels_t pixels=convert(p,t->internal,data);
        describe_conversion((unsigned)pixels.source_bytes,(unsigned)pixels.scratch_bytes,pixels.committed,pixels.type);
        glTexSubImage2D(target,level,x,y,w,h,GL_RGBA,pixels.type,pixels.ptr);
        GLenum error=glGetError();
        uint32_t uploaded=port_xbox_gl1_free_pages();
        bool released=release(pixels);
        end_texture(error,uploaded,released);
        if (error!=GL_NO_ERROR || !released) hold("subimage upload/release");
    }
    port_xbox_gl1_note_texture(true);
}
void port_xbox_gl1_read(GLint x, GLint y, GLsizei w, GLsizei h, GLenum fmt, GLenum type, GLvoid *data) {
    glFinish(); checked("draw completion before read");
    glReadPixels(x,y,w,h,fmt,type,data); checked("pixel readback");
}
