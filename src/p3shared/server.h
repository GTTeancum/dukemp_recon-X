// The process that owns an entity (entity_t::server), as far as p3shared reads it. The class name comes from the debug information
// of pmd.dll; the member is ours (game/game.h has the same class for duke_base).
#ifndef P3SHARED_SERVER_H
#define P3SHARED_SERVER_H

#include "p3/p3_entity.h"
#include "p3/p3_process.h"

class entity_proc_t : public vprocess_t {
public:
	int unk_c8[4];
	void *unk_d8[3];	// members up to world: prism3d/entity_proc.h and srv.h
	vptrlist_t entity_lists[33];
	bmem_manager data_mm;
	vdatalist_t data_list;
	bmem_manager list_mm;
	vptrlist_t root_and_active_lists[2];
	float frame_time;
	void *file;
	world_e *world;  // 0x3e0
};

#endif
