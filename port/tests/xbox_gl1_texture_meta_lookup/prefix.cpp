#include <stdint.h>
#include <stddef.h>
#include <cstdlib>
#include <cstdio>
#include <cstring>
using GLuint=uint32_t;using GLint=int32_t;using GLsizei=int32_t;
#define DUKEMP_XBOX_DXT_TEXTURES 1
static unsigned checks;
static void ck(bool ok){++checks;if(!ok){fprintf(stderr,"HOLD %u\n",checks);abort();}}
[[noreturn]] static void hold(const char*s){fprintf(stderr,"unexpected hold %s\n",s);abort();}
