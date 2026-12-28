#ifndef PMD_ENGINE_INLINE_H
#define PMD_ENGINE_INLINE_H
// Bodies of engine header inlines used by pmd.dll. Class and method names: debug information. Bodies: recovered from the
// inlined copies in pmd.dll. They belong into p3_memory.h / p3_render.h / p3_math.h.
#include "p3/p3_math.h"
#include "p3/p3_memory.h"
#include "p3/p3_containers.h"
#include "p3/p3_render.h"
#include "p3/if_ci.h"
#include "p3/if_rend.h"

// c_item_t::flags (names are ours, see prism3d/mem_inl.h)
#define CI_MLRU 0x0001  // memory is discardable: tracked by atime and the memory LRU list
#define CI_NOMLRU 0x0002  // never put there
#define CI_MEM 0x0008  // mem_data is loaded
#define CI_DESTROY 0x0010  // thrown away as soon as nobody holds it

inline int c_item_t::lock(int count)
{
	c_item_t *item = parent ? parent : this;
	item->locked += count;
	return item->locked;
}

inline int c_item_t::unlock(int count)
{
	c_item_t *item = parent ? parent : this;
	item->locked -= count;
	if (!item->locked && !((flags & (CI_MLRU | CI_NOMLRU)) + fixed))
		ci_mlru_add(this);
	return item->locked;
}

inline int c_item_t::fix(int count)
{
	c_item_t *item = parent ? parent : this;
	item->fixed += count;
	return item->fixed;
}

inline int c_item_t::unfix(int count)
{
	c_item_t *item = parent ? parent : this;
	item->fixed -= count;
	if (!item->fixed && !((flags & (CI_MLRU | CI_NOMLRU)) + locked))
		ci_mlru_add(this);
	return item->fixed;
}

// memory if it is loaded, NULL otherwise
inline void *c_item_t::get_mem_inval(unsigned char)
{
	if (!(flags & CI_MEM))
		return NULL;
	return mem_data;
}

inline void *c_item_t::get_mem(void)
{
	if (!(flags & CI_MEM))
		ci_ops->load(this);
	else if ((flags & CI_MLRU) && atime != manager->ticker) {
		atime = manager->ticker;
		ci_mlru_move_to_start(this);
	}
	return mem_data;
}

inline void *c_item_t::get_mem_fix(void)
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

inline void rpacket_t::dec_refs(void)
{
	refs--;
	if (!refs)
		rend_free_packet(this);
}



#endif
