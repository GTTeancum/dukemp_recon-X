#include <stdint.h>
#include <stddef.h>
#include <cstdlib>
#include <cstdio>
#include <cstring>
typedef long long Sint64;
struct ogg_t {unsigned id;bool closed;};
static unsigned checks,closed,freed,allocated;
static void ck(bool v){++checks;if(!v){fprintf(stderr,"HOLD %u\n",checks);abort();}}
static void ogg_close(ogg_t *o){ck(o&&!o->closed);o->closed=true;++closed;}
static void SDL_free(void*p){if(p){++freed;free(p);}}
#define SDL_zero(X) memset(&(X),0,sizeof(X))
