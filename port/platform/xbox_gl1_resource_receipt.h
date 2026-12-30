// Actual GL1 resource observer; no texture content is retained.
// Status6 is bounded conversion in flight, not successful upload; status3
// is one logical source upload completed, not a per-chunk count.
#ifndef DUKEMP_XBOX_GL1_RESOURCE_RECEIPT_H
#define DUKEMP_XBOX_GL1_RESOURCE_RECEIPT_H
#include <stdint.h>
struct resource_receipt_t {
    uint32_t magic[4],version,size,sequence,status;
    uint32_t kind,attempts,completed,id,level,width,height,source_format,internal_format,
      native_type,input_bytes,scratch_bytes,scratch_virtual,free_before,free_converted,
      free_uploaded,free_released,gl_error,staging_live,staging_peak,staging_allocations,
      expected_mips;
};
extern "C" volatile resource_receipt_t duke_xbox_resource_receipt;
#endif
