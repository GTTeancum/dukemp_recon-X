#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#include <stdint.h>
#include <math.h>
#define P3_API
#include "p3/p3_entity.h"
#include "p3/p3_collide.h"

static unsigned checks, allocs, frees, live, peak;
static void check(bool ok) { ++checks; if(!ok) abort(); }
static void *mem_sys_alloc(unsigned n) {
    check(n==104); void *p=malloc(n); check(p!=NULL);
    ++allocs; live+=n; if(live>peak)peak=live; return p;
}
static void mem_sys_free(void *p) {
    check(p!=NULL && live>=104); free(p); ++frees; live-=104;
}
struct fixture_force_table_t { void remove_all() {} };
#define DUKEMP_FIXTURE_OWNER(TYPE) struct TYPE { \
    fixture_force_table_t force_table; cdata_t *collision_data; \
    TYPE():collision_data(NULL){} ~TYPE(); void build_collision_data(); \
};

DUKEMP_FIXTURE_OWNER(baseline_owner)
DUKEMP_FIXTURE_OWNER(shared_owner)
#undef DUKEMP_FIXTURE_OWNER
