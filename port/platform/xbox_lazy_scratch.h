#ifndef DUKEMP_XBOX_LAZY_SCRATCH_H
#define DUKEMP_XBOX_LAZY_SCRATCH_H
// Each caller owns one stable, bounded byte range until release. Preparing
// a range commits only newly needed pages and never erases old contents.
extern "C" char *port_xbox_lazy_scratch_reserve(unsigned capacity);
extern "C" int port_xbox_lazy_scratch_prepare(char *base,unsigned used,unsigned count,unsigned stride);
extern "C" int port_xbox_lazy_scratch_release(char *base);
#endif
