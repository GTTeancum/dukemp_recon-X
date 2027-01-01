
// Positive ordinary descriptor ownership only. No animation asset or invalid handle.
class def_obj_t;
static void error(const char *,...){CK(false);}
static void *owned_arrays[16];
static unsigned arrays_allocated,arrays_freed,arrays_live;
static void *allocate_array(size_t n) {
    if(!n)return 0;
    unsigned i=0;while(i<16&&owned_arrays[i])++i;CK(i<16);
    void *p=calloc(1,n);CK(p);owned_arrays[i]=p;++arrays_allocated;++arrays_live;return p;
}
static void mem_sys_free(void *p) {
    if(!p)return;
    unsigned i=0;while(i<16&&owned_arrays[i]!=p)++i;CK(i<16&&arrays_live);
    owned_arrays[i]=0;++arrays_freed;--arrays_live;free(p);
}
class ai_server_t {
public:
    vptrlist_t anim_sets;
    ai_server_t(bmem_manager *bm):anim_sets(bm){}
    void unload_anim_sets(bool all);
};
