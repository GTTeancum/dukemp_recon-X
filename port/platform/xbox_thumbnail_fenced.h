// Bounded synchronous menu thumbnail readback. The caller exclusively owns
// the renderer/backbuffer for this transaction; no draw, present, mode change,
// asynchronous callback or other renderer entry is permitted between reads.
// Only one completion fence; no mutable global skip flag or framebuffer access.
#ifndef DUKEMP_XBOX_THUMBNAIL_FENCED_H
#define DUKEMP_XBOX_THUMBNAIL_FENCED_H
#include "xbox_thumbnail_rgb.h"

struct port_thumbnail_frame {
    uint32_t address,width,height,pitch;
};
enum port_thumbnail_result {
    PORT_THUMBNAIL_COMPLETE=1,
    PORT_THUMBNAIL_UNSUPPORTED=2,
    PORT_THUMBNAIL_OWNER_CHANGED=3,
    PORT_THUMBNAIL_READ_FAILED=4
};
typedef bool (*port_thumbnail_snapshot)(void *,port_thumbnail_frame *);
typedef bool (*port_thumbnail_fence)(void *);
struct port_thumbnail_ops {
    port_thumbnail_snapshot snapshot;
    port_thumbnail_fence fence;
    port_xbox_thumbnail_row row;
};
static inline bool port_thumbnail_frame_valid(const port_thumbnail_frame &s) {
    return s.address&&s.width==640&&s.height==480&&s.pitch==2560;
}
static inline bool port_thumbnail_same_frame(const port_thumbnail_frame &a,const port_thumbnail_frame &b) {
    return port_thumbnail_frame_valid(a)&&port_thumbnail_frame_valid(b)&&a.address==b.address;
}
static inline bool port_thumbnail_buffers_valid(unsigned char *row,size_t rb,
                                                   unsigned char *out,size_t ob) {
    const size_t rsz=640u*3u,osz=128u*64u*3u;
    if(!row||!out||rb<rsz||ob<osz)return false;
    const uintptr_t r=(uintptr_t)row,o=(uintptr_t)out;
    return r<=UINTPTR_MAX-rsz&&o<=UINTPTR_MAX-osz&&
        !(r<o+osz&&o<r+rsz);
}
// On failure the output may contain a prefix of the thumbnail. The caller
// must not publish it. Owner change wins over a coincident read failure.
// The expected frame comes from the real prior source-owned snapshot.
static inline port_thumbnail_result port_thumbnail_fenced_capture(
    const port_thumbnail_frame &expected,const port_thumbnail_ops &ops,void *ctx,
    unsigned char *row,size_t rb,unsigned char *out,size_t ob)
{
    if(!port_thumbnail_frame_valid(expected)||!ops.snapshot||!ops.fence||!ops.row||
       !port_thumbnail_buffers_valid(row,rb,out,ob))return PORT_THUMBNAIL_UNSUPPORTED;
    port_thumbnail_frame now={};
    if(!ops.snapshot(ctx,&now)||!port_thumbnail_same_frame(expected,now))
        return PORT_THUMBNAIL_OWNER_CHANGED;
    const bool fenced=ops.fence(ctx);
    now={};
    if(!ops.snapshot(ctx,&now)||!port_thumbnail_same_frame(expected,now))
        return PORT_THUMBNAIL_OWNER_CHANGED;
    if(!fenced)return PORT_THUMBNAIL_READ_FAILED;
    const bool ok=port_xbox_thumbnail_rgb(640,480,128,64,row,rb,out,ob,ops.row,ctx);
    now={};
    if(!ops.snapshot(ctx,&now)||!port_thumbnail_same_frame(expected,now))
        return PORT_THUMBNAIL_OWNER_CHANGED;
    return ok?PORT_THUMBNAIL_COMPLETE:PORT_THUMBNAIL_READ_FAILED;
}
#endif
