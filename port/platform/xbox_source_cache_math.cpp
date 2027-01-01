// Same source-cache accounting, in a separate optimized Xbox-only TU.
#if !defined(DUKEMP_XBOX) || !defined(DUKEMP_XBOX_SOURCE_SMALL_STORAGE)
#error This owner requires the existing small-storage source cache ABI.
#endif
#define port_xbox_cache_add duke_cache_math_add_impl
#define port_xbox_cache_seen duke_cache_math_seen_impl
#define port_xbox_cache_retained duke_cache_math_retained_impl
#define port_xbox_cache_eligible duke_cache_math_eligible_impl
#define port_xbox_storage_plan duke_cache_math_plan_impl
#define port_xbox_storage_commit duke_cache_math_commit_impl
#include "xbox_source_texture_cache.h"
#include <stddef.h>
typedef char cache_fast_abi[(sizeof(port_xbox_cache_item)==64&&offsetof(port_xbox_cache_item,storage)==40&&sizeof(port_xbox_cache_totals)==832&&offsetof(port_xbox_cache_totals,storage_account)==592&&offsetof(port_xbox_cache_totals,cold_releasable)==824)?1:-1];
extern "C" bool duke_xbox_source_cache_add_optimized(port_xbox_cache_totals &t,const port_xbox_cache_item &i) {
    return port_xbox_cache_add(t,i);
}
