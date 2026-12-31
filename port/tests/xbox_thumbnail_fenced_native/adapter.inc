#if defined(DUKEMP_XBOX_MENU_THUMBNAIL_FENCED)
#include "xbox_thumbnail_fenced.h"
namespace {
uint32_t thumbnail_fixture_counts[3];
bool thumbnail_snapshot(void *,port_thumbnail_frame *out) {
    port_xbox_gl1_buffer_t b;
    if(!out||!port_xbox_gl1_backbuffer(&b))return false;
    *out={b.address,b.width,b.height,b.pitch};++thumbnail_fixture_counts[0];return true;
}
bool thumbnail_fence(void *) {
    glFinish();checked("draw completion before read");++thumbnail_fixture_counts[1];return true;
}
bool thumbnail_row(void *,unsigned y,unsigned char *row,size_t bytes) {
    if(!row||y>=480||bytes!=640u*3u)return false;
    // Original renderer's h=1 hbmp_flip does no swaps; all legal pack
    // alignments divide 1920. This is the same public PBGL row read.
    glReadPixels(0,(GLint)y,640,1,GL_RGB,GL_UNSIGNED_BYTE,row);
    checked("pixel readback");++thumbnail_fixture_counts[2];return true;
}
}
extern "C" void duke_thumbnail_fenced_fixture_counts(uint32_t out[3]) {
    for(unsigned i=0;i<3;++i)out[i]=thumbnail_fixture_counts[i];
}
extern "C" unsigned port_xbox_gl1_thumbnail_fenced(
    const port_xbox_gl1_buffer_t *before,unsigned char *row,size_t rb,
    unsigned char *out,size_t ob)
{
    if(!before)return PORT_THUMBNAIL_UNSUPPORTED;
    const port_thumbnail_frame expected={before->address,before->width,before->height,before->pitch};
    const port_thumbnail_ops ops={thumbnail_snapshot,thumbnail_fence,thumbnail_row};
    return port_thumbnail_fenced_capture(expected,ops,nullptr,row,rb,out,ob);
}
#endif
