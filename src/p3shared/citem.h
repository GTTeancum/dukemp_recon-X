// Inline members of c_item_t (names and signatures: pmd.dll debug information).
#ifndef CITEM_H
#define CITEM_H
#include "p3/p3_memory.h"
#include "p3/if_ci.h"

enum {  // c_item_t::flags, see prism3d/mem_inl.h; names: ours
	CI_MLRU = 1,
	CI_NOMLRU = 2,
	CI_HW = 4,
	CI_MEM = 8
};

inline int c_item_t::fix(int n)
{
	c_item_t *item = parent ? parent : this;
	return item->fixed += n;
}

inline int c_item_t::unfix(int n)
{
	c_item_t *item = parent ? parent : this;
	item->fixed -= n;
	if (!item->fixed && !((flags & (CI_MLRU | CI_NOMLRU)) + locked))
		ci_mlru_add(this);
	return item->fixed;
}

inline void *c_item_t::get_mem()
{
	if (!(flags & CI_MEM))
		ci_ops->load(this);
	else if ((flags & CI_MLRU) && atime != manager->ticker) {
		atime = manager->ticker;
		ci_mlru_move_to_start(this);
	}
	return mem_data;
}

inline void *c_item_t::get_mem_fix()
{
	if (!(flags & CI_MEM)) {
		if (!ci_ops->load(this))
			return NULL;
	} else if ((flags & CI_MLRU) && atime != manager->ticker) {
		atime = manager->ticker;
		ci_mlru_move_to_start(this);
	}
	fix(1);
	return mem_data;
}

inline void *c_item_t::get_hw()
{
	if (!(flags & CI_HW))
		ci_ops->hw_load(this);
	else if (atime != manager->ticker) {
		atime = manager->ticker;
		ci_hwlru_move_to_start(this);
	}
	return hw_data;
}
#endif
