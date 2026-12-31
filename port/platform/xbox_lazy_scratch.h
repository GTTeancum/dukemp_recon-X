#ifndef DUKEMP_XBOX_LAZY_SCRATCH_H
#define DUKEMP_XBOX_LAZY_SCRATCH_H
// Each caller owns one stable, bounded byte range until release. Preparing
// a range commits only newly needed pages and never erases old contents.
extern "C" char *port_xbox_lazy_scratch_reserve(unsigned capacity);
extern "C" int port_xbox_lazy_scratch_prepare(char *base,unsigned used,unsigned count,unsigned stride);
extern "C" int port_xbox_lazy_scratch_release(char *base);
// Only call for a trusted, currently live source-owned reservation.
// data_committed excludes the metadata page; reserved includes it.
struct port_xbox_lazy_scratch_info_t {
    unsigned capacity,data_committed,reserved;
};
extern "C" int port_xbox_lazy_scratch_snapshot(char *base,unsigned expected_capacity,
        port_xbox_lazy_scratch_info_t *out);
// Caller has already allocated and owns the distinct destination extent.
// Copies the entire committed old prefix, capped at old capacity, then really
// releases old. On failure caller retains old publication and frees dst.
// *copied is set only after successful release.
extern "C" int port_xbox_lazy_scratch_retire_to(char *base,unsigned expected_capacity,
        void *dst,unsigned dst_capacity,unsigned *copied);
#endif
